"""Character-only scope accounting on the already verified paired Tempest route."""
import math
from collections import Counter

from Tools import FrameAudit
from Tools.Performance.Qualification import Capture


# Gear calls DryingRate (Shade) *before* Sample (Exposure). Cloth encloses
# Display, and Pose encloses optional Soles. Never add those children again.
DIRECT = ("Cloth", "Pose", "Exposure", "Shade", "Hair")
CHILDREN = {"Cloth": "Display", "Pose": "Soles", "Hair": "Guides"}
PREFIX = "GameThread/Wanderer"
CONTEXT = ("Exclusive/GameThread/Animation", "Exclusive/GameThread/CharacterMovement",
           "Exclusive/RenderThread/STAT_SkinningSceneExtension", "AnimationParallelEvaluation/TotalTaskTime")
COUNTS = ("Ticks/Character", "Ticks/CharacterMovementComponent", "Ticks/SkeletalMeshComponent",
          "AnimationParallelEvaluation/NumberOfTasks")
WREN_TICKS = ("Ticks/ExplorerMotion", "Ticks/ExplorerWardrobe")
PHASES = ("sprint", "released", "wind_change", "restored")


def require(ok):
    if not ok:
        raise ValueError("Incomplete or inconsistent character capture")


def stats(values):
    return dict(**FrameAudit.summary(values), mean=math.fsum(values)/len(values), zero=values.count(0),
                positive=FrameAudit.summary(x for x in values if x > 0))


def measure(header, rows, anchors, *, classic):
    """Call after validating flags, log, roles, route, CSV identity and event order."""
    require(len(anchors) == 5 and 10 < len(rows) <= 3000)
    cuts = [5, *(i for i, _ in anchors[1:-1]), len(rows)-5]
    require(all(a < b for a, b in zip(cuts, cuts[1:])))
    counts = Counter(header)

    def read(key, integer=False):
        require(counts[key] == 1)
        j = header.index(key)
        require(all(len(row) > j and row[j] for row in rows))
        col = [float(row[j]) for row in rows]
        require(all(math.isfinite(x) and 0 <= x < 1e8 and (not integer or x.is_integer()) for x in col))
        return col

    frame = read("FrameTime")
    require(all(frame))
    context = {k: read(k) for k in CONTEXT if k in counts}
    keys = COUNTS if classic else COUNTS+WREN_TICKS
    ticks = {k: read(k, True) for k in keys}
    names = {k for k in header if k.startswith(PREFIX)}
    expected = {PREFIX+k for k in (*DIRECT, "Display")}
    if classic:
        require(not names and not any(k.startswith("Ticks/Explorer") for k in counts)
                and "WandererAdvances" not in counts)
    else:
        require(expected <= names <= expected | {PREFIX+"Soles", PREFIX+"Guides"})
        require((PREFIX+"Guides" in names) == ("WandererAdvances" in counts))
        if PREFIX+"Guides" in names:
            # Successful solver updates, not simulated or visible hair counts.
            ticks["WandererAdvances"] = read("WandererAdvances", True)
            require(all(v <= n for v, n in zip(ticks["WandererAdvances"], ticks["Ticks/ExplorerWardrobe"])))
    scopes = {k[len(PREFIX):]: read(k) for k in sorted(names)}
    residual = None
    if not classic:
        for outer, child in CHILDREN.items():
            if child in scopes:
                require(all(b <= a+.00011 for a, b in zip(scopes[outer], scopes[child])))
        residual = [max(0., a-b) for a, b in zip(scopes["Cloth"], scopes["Display"])]
        selected = [math.fsum(v) for v in zip(*(scopes[k] for k in DIRECT))]

    def window(begin, end):
        indices = range(begin, end)
        active = [i for i in indices if ticks["Ticks/Character"][i]]
        require(active)
        # Tick counts are process aggregates. Do not infer a number of actors
        # drawn or divide time evenly between the four pawn instances.
        histogram = {k: dict(sorted(Counter(int(v[i]) for i in indices).items())) for k, v in ticks.items()}
        worst = max(indices, key=frame.__getitem__)
        result = dict(begin_raw=begin, end_exclusive=end, rows=end-begin, active=len(active),
                      tick_histogram=histogram, frame_ms=stats(frame[begin:end]), worst_frame_raw=worst,
                      engine_context={k: stats(v[begin:end]) for k, v in context.items()}, named_gt=None)
        if not classic:
            peak = max(indices, key=selected.__getitem__)
            require(selected[peak] > 0)
            result["named_gt"] = dict(scopes_ms={k: stats(v[begin:end]) for k, v in scopes.items()},
                                      selected_ms=stats(selected[begin:end]), selected_peak_raw=peak,
                                      frame_on_selected_peak_ms=frame[peak], selected_on_worst_frame_ms=selected[worst],
                                      cloth_outside_display_ms=stats(residual[begin:end]))
        return result

    def tail(begin):
        # The CSV and the live end-frame window are distinct clocks. Reuse the
        # same tail definition, retaining raw indices and both untrimmed ends.
        count = (len(frame)-begin+99)//100
        slow = sorted(range(begin, len(frame)), key=frame.__getitem__, reverse=True)[:count]
        return dict(begin_raw=begin, pace=Capture.pace(frame[begin:], 60),
                    slowest=[dict(raw=i, ms=frame[i], named_gt_ms=None if classic else selected[i])
                             for i in slow])

    return dict(arm="classic" if classic else "wren", scope="paired PIE process",
                raw_csv=tail(0), last_512_csv=tail(max(0, len(frame)-512)),
                selected_fields=[] if classic else list(DIRECT), per_role_ms=None, character_gpu_ms=None,
                retained=window(cuts[0], cuts[-1]),
                phases={phase: window(a, b) for phase, a, b in zip(PHASES, cuts, cuts[1:])})

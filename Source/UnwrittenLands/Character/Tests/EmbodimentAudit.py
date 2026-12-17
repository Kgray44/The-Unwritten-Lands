"""Compare character and whole-view counters in two complete UE CsvProfiles.
Use -B. Omit captures. Confirm matching scene, viewport, power and load separately.
Counter scopes can overlap. Zero samples are missing, never a measured cost.
"""
from pathlib import Path
import argparse
import math
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "Tools"))
import FrameAudit as frame

counters = (
    "Exclusive/GameThread/CharacterMovement",
    "Exclusive/GameThread/Animation",
    "AnimationParallelEvaluation/TotalTaskTime",
    "Exclusive/RenderThread/STAT_SkinningSceneExtension",
    "Ticks/SkeletalMeshComponent",
    "WandererHair",
    "WandererCloth",
    "WandererDisplay",
    "WandererPose",
    "WandererExposure",
    "WandererShade",
    "RHI/DrawCalls",
    "RHI/PrimitivesDrawn",
)


trial_flags = ("Embodiment", "ExplorerStride", "ExplorerLayers", "ExplorerBody", "ExplorerPack",
               "ExplorerOutfit", "ExplorerExpression", "ExplorerNoCloak", "ExplorerClassicPortrait", "ExplorerBriar",
               "ExplorerHazel", "ExplorerShots")


def trial_options(stream):
    # Only report known switches. The raw trailer may include private paths.
    trailer = ""
    for line in stream:
        if line.startswith("[HasHeaderRowAtEnd]"):
            trailer = line
    tokens = {word.strip('"') for word in trailer.lower().partition("[commandline],")[2].split()}
    if not tokens:
        raise ValueError("Missing command line in CSV metadata")
    if "-checkexplorermantle" in tokens:
        raise ValueError("Run full mantle verification separately from display timing")
    if tokens & {"-benchmark", "-usefixedtimestep", "-deterministic"} or any(
            token.startswith(("-fps=", "-fixedfps=")) for token in tokens):
        raise ValueError("Use a real-time trial for performance comparison")
    return [key for key in trial_flags if "-"+key.lower() in tokens]


def scope_column(header, name):
    # In 5.9 global timing scopes still include the emitting thread.
    # Preserve older captures without selecting worker or exclusive variants.
    labels = (name, "GameThread/"+name) if name.startswith("Wanderer") else (name,)
    matches = [i for i, key in enumerate(header) if key in labels]
    if len(matches) > 1:
        raise ValueError("Ambiguous counter " + name)
    return matches[0] if matches else None


def measure(path):
    with path.open(encoding="utf-8-sig", errors="replace", newline="") as stream:
        timings = frame.audit(stream, 5)
        stream.seek(0)
        header, rows, _ = frame.capture(stream)
        stream.seek(0)
        timings["character"] = trial_options(stream)
        if "ExplorerShots" in timings["character"]:
            raise ValueError("Omit -ExplorerShots for timing")
    observed = {}
    for key in counters:
        col = scope_column(header, key)
        if col is None:
            continue
        values = [float(r[col]) for r in rows[5:-5] if col < len(r) and r[col]]
        if any(v < 0 or not math.isfinite(v) for v in values):
            raise ValueError("Invalid counter " + key)
        observed[key] = frame.summary([v for v in values if v > 0])
    return timings, observed


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("candidate", type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--portraits", action="store_true",
                      help="Compare the same paired wardrobe with classic and Windward heads")
    mode.add_argument("--briar", action="store_true",
                      help="Compare the fitted Windward and Briar heads with the same mantle")
    mode.add_argument("--hazel", action="store_true",
                      help="Compare two identical Briar outfits with the Hazel material on the second")
    mode.add_argument("--classic", action="store_true",
                      help="Compare the paired baseline with the first wardrobe portrait")
    mode.add_argument("--wardrobe", action="store_true",
                        help="Require the two-player baseline and the full unladen outfit with pose scopes")
    args = parser.parse_args()
    runs = [measure(path) for path in (args.baseline, args.candidate)]
    if runs[0][0]["context"] != runs[1][0]["context"]:
        parser.error("Different route flags or capture contexts")
    if args.wardrobe or args.portraits or args.classic or args.briar or args.hazel:
        if "PairAudit" not in runs[0][0]["context"]["flags"]:
            parser.error("Missing expected two-player route")
        equipped = ["Embodiment", "ExplorerStride", "ExplorerOutfit", "ExplorerExpression"]
        classic = equipped + ["ExplorerClassicPortrait"]
        baseline = classic if args.portraits else []
        candidate = classic if args.classic else equipped
        if args.briar:
            baseline, candidate = equipped, equipped + ["ExplorerBriar"]
        if args.hazel:
            baseline = equipped + ["ExplorerBriar"]
            candidate = baseline + ["ExplorerHazel"]
        if runs[0][0]["character"] != baseline or runs[1][0]["character"] != candidate:
            parser.error("Unexpected character switches")
        required = ["WandererHair", "WandererCloth", "WandererPose", "WandererExposure"]
        if args.briar or args.hazel:
            required.append("WandererDisplay")
        for key in required:
            if ((key in runs[0][1]) != bool(baseline) or
                    (baseline and not runs[0][1].get(key)) or not runs[1][1].get(key)):
                parser.error("Unexpected or missing candidate scope " + key)
    for label, (timings, observed) in zip(("baseline", "candidate"), runs):
        print(label, timings["raw_frames"] - 10, "measured frames")
        print("Character switches", ", ".join(timings["character"]) or "none")
        print(f"Elapsed {timings['elapsed_s']:.2f}s, mean {timings['mean_hz']:.2f} Hz, "
              f"slowest percent {timings['low_1pct_hz']:.2f} Hz, "
              f"over 33.3 ms {timings['over_33_3_ms']}, over 50 ms {timings['over_50_ms']}")
        for group, keys, unit in (("times_ms", frame.TIMES, "ms"),
                                  ("gauges", ("PhysicalUsedMB", "GPUMem/LocalUsedMB",
                                              "GPUMem/LocalBudgetMB"), "MB")):
            for name in keys:
                value = timings[group][name]
                if value is None:
                    print(name, "not measured")
                else:
                    print(name, f"n={value['n']} median={value['median']:.3f} "
                          f"p95={value['p95']:.3f} max={value['maximum']:.3f} {unit}")
        for counter in counters:
            value = observed.get(counter)
            if not value:
                print(counter, "not measured")
                continue
            print(counter, f"n={value['n']} median={value['median']:.4f} p95={value['p95']:.4f}")

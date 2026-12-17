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
    "WandererPose",
    "WandererExposure",
    "WandererShade",
    "RHI/DrawCalls",
    "RHI/PrimitivesDrawn",
)


trial_flags = ("Embodiment", "ExplorerStride", "ExplorerLayers", "ExplorerBody", "ExplorerPack",
               "ExplorerOutfit", "ExplorerExpression", "ExplorerNoCloak", "ExplorerShots")


def trial_options(stream):
    # Only report known switches. The raw trailer may include private paths.
    trailer = ""
    for line in stream:
        if line.startswith("[HasHeaderRowAtEnd]"):
            trailer = line
    tokens = {word.strip('"') for word in trailer.lower().partition("[commandline],")[2].split()}
    return [key for key in trial_flags if "-"+key.lower() in tokens]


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
        if key not in header:
            continue
        col = header.index(key)
        values = [float(r[col]) for r in rows[5:-5] if col < len(r) and r[col]]
        if any(v < 0 or not math.isfinite(v) for v in values):
            raise ValueError("Invalid counter " + key)
        observed[key] = frame.summary([v for v in values if v > 0])
    return timings, observed


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--wardrobe", action="store_true",
                        help="Require the two-player baseline and the full unladen outfit with pose scopes")
    args = parser.parse_args()
    runs = [measure(path) for path in (args.baseline, args.candidate)]
    if runs[0][0]["context"] != runs[1][0]["context"]:
        parser.error("Different route flags or capture contexts")
    if args.wardrobe:
        if "PairAudit" not in runs[0][0]["context"]["flags"]:
            parser.error("Missing expected two-player route")
        if runs[0][0]["character"] or runs[1][0]["character"] != [
                "Embodiment", "ExplorerStride", "ExplorerOutfit", "ExplorerExpression"]:
            parser.error("Unexpected character switches")
        for key in ("WandererHair", "WandererCloth", "WandererPose", "WandererExposure"):
            if runs[0][1].get(key) or not runs[1][1].get(key):
                parser.error("Unexpected or missing candidate scope " + key)
    for label, (timings, observed) in zip(("baseline", "candidate"), runs):
        print(label, timings["raw_frames"] - 10, "measured frames")
        print("Character switches", ", ".join(timings["character"]) or "none")
        for counter in counters:
            value = observed.get(counter)
            if not value:
                print(counter, "not measured")
                continue
            print(counter, f"n={value['n']} median={value['median']:.4f} p95={value['p95']:.4f}")

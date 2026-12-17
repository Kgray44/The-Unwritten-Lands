"""Audit the full 24 Hz EmbodimentWardrobe route, optionally against a second run.

python -B EmbodimentMantle.py Local/Smile-road.log [Local/Mantle-road.log]

Each take requests a Shot. Its render can share a frame number with the
request. Match the yoke report to the screenshot frame, after the request.
Rear shoulder gaps measure vertices against padded arm segments in cm.
This script does not inspect images or establish clearance of the skinned mesh.
"""
import argparse
from dataclasses import dataclass
import math
from pathlib import Path
import re
from statistics import median

LABELS = [
    "Three-quarter", "Front", "Collar", "Portrait", "Profile", "Boots", "Back", "Braid",
    "Wave", "Palm", "Lower", "Side", "Base fabric", "Road clothes", "Full outfit"
] + [f"Weather {p} frame {i}" for p in range(1, 6) for i in range(1, 8)]
EXAMPLES = {8: "Wave", 9: "Palm", 26: "Jump window", 49: "Rest"}
FLAGS = {"-unattended", "-benchmark", "-fps=24", "-ExplorerShots", "-FaceControls",
         "-ExplorerStride", "-ExplorerOutfit", "-Embodiment", "-ExplorerExpression",
         "-CheckExplorerMantle"}
EVENT = re.compile(r"\[\s*(\d+)\]Log\w+: (?:Display: )?"
                   r"(EMBODY_(?:YOKE|TAKE|WOOL|OUTFIT)|Tracing Screenshot) (.*)$")


def require(ok, detail):
    if not ok:
        raise ValueError(detail)


def fields(text, keys):
    pairs = re.findall(r"\b(\w+)=([^\s]+)", text)
    require(len(pairs) == len(keys) and set(dict(pairs)) == set(keys), f"Bad record {text}")
    values = {k: float(v) for k, v in pairs}
    require(all(map(math.isfinite, values.values())), f"Nonfinite record {text}")
    return values


@dataclass
class Run:
    flags: set
    size: tuple
    ids: list
    shots: dict
    samples: list
    profiles: list
    result: dict


def yoke(text):
    keys = ["vertices", "shear", "max", "lift", "caps", "left", "right"]
    if "inside=" in text or "gap=" in text:
        keys += ["inside", "gap"]
    y = fields(text, keys)
    require(0 < y["caps"] <= y["vertices"] and y["caps"].is_integer() and
            y["vertices"].is_integer(), "Invalid cap or vertex count")
    # VerifyYoke compares three components with a tolerance of 1e-9 each.
    require(0 <= y["max"] <= math.sqrt(3)*1.e-9, "Normal error exceeds tolerance")
    require(abs(y["shear"]) <= 4/22+.000001 and 0 <= y["lift"] <= 2.8 and
            0 <= min(y["left"], y["right"]) <= max(y["left"], y["right"]) <= 9.4,
            "Out-of-range shoulder motion")
    if "gap" in y:
        # Three-decimal logging can round a small negative gap to -0.000.
        inside, gap = y["inside"], y["gap"]
        require(inside.is_integer() and 0 <= inside <= y["vertices"] and -10 <= gap < 1.e6
                and (gap <= 0 if inside else gap >= 0), "Invalid rear shoulder gap or count")
    return y


def parse(text):
    commands = re.findall(r"LogInit: Command Line: (.+)", text)
    require(len(commands) == 1 and "EmbodimentWardrobe.py" in commands[0],
            "Need one EmbodimentWardrobe run")
    flags = {k for k in commands[0].split() if k.startswith("-") and
             not k.startswith(("-abslog=", "-ExecCmds=", "-ModelContextProtocolPort="))}
    require(FLAGS <= flags, "Expected the full 24 Hz diagnostic route")
    if "-ExplorerRearEase" in flags:
        require(text.count("EMBODY_SLEEVE rear_ease=1.000")==1, "Missing fitted rear sleeve curve")
    require("Log file closed" in text and not re.search(
        r": Error:|LogMaterial: Warning:|EMBODY_\w+ (?:FAIL|DEFER)|GENESIS_REVIEW YIELD", text),
        "Incomplete log, error, material warning or interrupted route")
    ids, samples, profiles = [], [], []
    shots = {}
    pending = size = result = None
    # Frame numbers wrap from 999 to 0. Use chronological order, never
    # join distant records on a raw three-digit frame number.
    frame = previous = 0
    for line in text.splitlines():
        event = EVENT.search(line)
        if not event:
            continue
        raw, kind, data = event.groups()
        delta = (int(raw)-previous) % 1000
        require(not samples or delta < 100, f"Unexpected frame order at {raw}")
        frame += delta
        previous = int(raw)
        if kind == "EMBODY_YOKE":
            sample = yoke(data)
            if samples:
                require(samples[-1][0] < frame, f"Repeated yoke frame {frame}")
                require(samples[0][1].keys() == sample.keys() and all(
                    sample[k] == samples[0][1][k] for k in ("vertices", "caps")),
                    "Missing shoulder fields or changed topology")
            samples.append((frame, sample))
        elif kind == "EMBODY_WOOL":
            p = len(profiles)
            wool = fields(re.sub(r"hem=<.*?> ", "", data),
                          ["phase", "steps", "rain", "shoulder", "wet", "sun", "dry", "hair_cm", "speed"])
            require(p < 5 and wool["phase"] == p and len(ids) == 18+7*p and
                    (not profiles or profiles[-1]["steps"] < wool["steps"]) and
                    all(0 <= wool[k] <= 1 for k in ("shoulder", "wet", "rain")), "Bad weather sequence")
            profiles.append(wool)
        elif kind == "EMBODY_TAKE":
            i = len(ids)
            require(pending is None and result is None and i < 50 and data == f"{i} {LABELS[i]}",
                    f"Missing, duplicate or mislabeled take {i}")
            pending = frame, len(samples)
        elif kind == "Tracing Screenshot":
            capture = re.fullmatch(r'"ScreenShot(\d+)" taken with size: (\d+) x (\d+)', data)
            require(capture and pending is not None and frame-pending[0] in (0, 1),
                    f"Unmatched screenshot at {raw}")
            photo, w, h = map(int, capture.groups())
            require(w > 0 and h > 0 and (not ids or (photo == ids[-1]+1 and size == (w,h))),
                    f"Discontinuous screenshot IDs or size at {photo}")
            i = len(ids)
            visible = i not in (12, 13)
            require(len(samples)-pending[1] == int(visible) and samples and
                    (samples[-1][0] == frame) == visible, f"Yoke mismatch on take {i}")
            if visible:
                shots[i] = samples[-1][1]
            ids.append(photo)
            size = w, h
            pending = None
        else:
            require(result is None and data.startswith("PASS ") and len(ids) == 50,
                    "Expected one successful route completion after take 49")
            result = fields(data, ["frames", "steps", "checks", "contacts", "max_wet", "end"])

    require(result and result["frames"] == len(ids) == 50 and len(profiles) == 5 and
            result["steps"] >= profiles[-1]["steps"] and result["checks"] >= result["contacts"] > 5,
            "Missing completion, frames, contacts or profiles")
    require(max(p["wet"] for p in profiles) <= result["max_wet"] <= 1 and
            result["max_wet"] >= .25 and 0 <= result["end"] < result["max_wet"],
            "Inconsistent hem moisture or no recovery")
    for i in (8, 9):
        require(shots[i]["right"] > shots[i]["left"] and shots[i]["lift"] == 0,
                f"No independent right sleeve response on {LABELS[i]}")
    require(min(shots[26][k] for k in ("left", "right", "lift")) > 0,
            "No bilateral lift in the jump window")
    require(profiles[-1]["speed"] == 0 and all(shots[49][k] == 0 for k in ("left", "right", "lift")),
            "Final pose has not settled")
    return Run(flags, size, ids, shots, samples, profiles, result)


def report(name, run):
    rows = run.samples
    print(f"{name} PASS 50 takes, screenshots {run.ids[0]:05d}..{run.ids[-1]:05d}, "
          f"{len(run.shots)} visible, {len(rows)} yoke samples, "
          f"max normal error {max(y['max'] for _,y in rows):.4g}")
    print("  Five profile hem readings", *(p["wet"] for p in run.profiles),
          "peak", run.result["max_wet"], "end", run.result["end"])
    for i, label in EXAMPLES.items():
        y = run.shots[i]
        suffix = f", rear gap {y['gap']:.3f} cm, inside {y['inside']:.0f}" if "gap" in y else ""
        print(f"  {run.ids[i]:05d} {label} lift {y['lift']:.3f} cm, "
              f"L {y['left']:.3f} R {y['right']:.3f}{suffix}")
    if "gap" in rows[0][1]:
        worst, y = min(rows, key=lambda row: row[1]["gap"])
        print(f"  Rear gap median {median(y['gap'] for _,y in rows):.3f} cm, "
              f"worst {y['gap']:.3f} cm at UE frame {worst} (unwrapped), "
              f"{sum(y['inside'] > 0 for _,y in rows)}/{len(rows)} samples with overlap")
    else:
        print("  No rear gap or overlap records in this build.")


def compare(base, trial):
    require((trial.flags==base.flags or trial.flags==base.flags|{"-ExplorerRearEase"})
            and base.size == trial.size and not set(base.ids)&set(trial.ids),
            "Use matching route flags and screenshot dimensions")
    require("gap" in trial.shots[8], "Candidate requires the new rear shoulder diagnostics")
    for i, label in EXAMPLES.items():
        a, b = base.shots[i], trial.shots[i]
        changes = " ".join(f"{key} {b[key]-a[key]:+.3f}" for key in ("lift", "left", "right", "gap")
                           if key in a)
        print(f"  {label} change in cm {changes}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("trial", nargs="?", type=Path)
    args = parser.parse_args()
    try:
        base = parse(args.baseline.read_text(encoding="utf-8-sig"))
        report(args.baseline.name, base)
        if args.trial:
            trial = parse(args.trial.read_text(encoding="utf-8-sig"))
            report(args.trial.name, trial)
            compare(base, trial)
        print("Rear vertex/arm probes measure sampled overlap. Inspect the actual frames for visual clearance.")
    except (ValueError, OSError) as exc:
        parser.error(str(exc))

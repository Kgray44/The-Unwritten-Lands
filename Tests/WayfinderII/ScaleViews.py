"""Verify the measured raster during the four existing ScaleRoute processes.

Add -RadianceReview to each controlled 2560x1600 run. Keep the normal
ScaleRoute --check after every exit for disk and screenshot evidence.
Then pass the same profile and the four log paths here in phase order.
This checks actual rendered frames independently of the saved values.
Inspect the hint in the screenshots separately. No game or file writes.
"""
import argparse
import json
from pathlib import Path
import re
import sys

import ScaleRoute as Route
from ScaleRoute import require

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools/Radiance"))
import Motion


def measure(text, windows):
    """Match each scale probe to three consecutive single-view game frames."""
    require(text.count("RAD_START frames=") == 1 and
            re.findall(r"RAD_STOP pending=(\d+)", text) == ["0"], "incomplete Radiance run")
    wanted = {start + i for start in windows.values() for i in (2, 3, 4)}
    # Exclude motion/mesh observations. Their coverage is independent of this check.
    records = (line for line in text.splitlines() if "RAD_VIEW " in line or "RAD_BUFFER " in line)
    views, _, _, buffers, _ = Motion.parse(records)
    selected = {}
    for (frame, key), v in views.items():
        if frame not in wanted:
            continue
        require(key and frame not in selected and frame in buffers, f"ambiguous or unpresented view {frame}")
        buf = buffers[frame]
        primary = tuple(map(int, v["primary"].split(",")))
        output = tuple(map(int, v["output"].split(",")))
        require(len(primary) == len(output) == 4 and primary[:2] == output[:2] == (0, 0)
                and min(*primary[2:], *output[2:]) > 0, f"invalid rectangle {frame}")
        require(Motion.numbers(buf["size"], 2) == Motion.numbers(v["target"], 2)
                == Motion.numbers(v["secondary"], 2) == output[2:]
                and v["dynamic"] in ("0", "1") and v["cut"] == "0"
                and all(float(v[k]) == 1 for k in ("scale", "overscan", "crop")),
                f"uncontrolled view {frame}")
        mode = tuple(v[k] for k in ("aa", "method", "dpi", "mode", "hdr", "hdrTarget", "format", "gamut"))
        selected[frame] = key, primary[2:], output[2:], mode + (buf["format"],)
    require(wanted == selected.keys(), f"missing measured frames {sorted(wanted - selected.keys())}")
    result = {}
    for name, start in windows.items():
        frames = range(start + 2, start + 5)
        group = {selected[f] for f in frames}
        require(len(group) == 1, f"unstable {name} at {start}")
        _, primary, output, mode = group.pop()
        result[name] = dict(frames=list(frames), primary=primary, output=output, mode=mode)
    return result


def phase_views(phase, text, profile):
    probes = Route.check_log(phase, text, profile)
    marks = list(re.finditer(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text))
    windows = {}
    for i, (frame, command, probe) in enumerate(Route.route(phase)):
        if command != Route.GROUP:
            continue
        label, _ = probe
        # CSV frame and engine frame are separate clocks. Require each selected
        # view to occur between the group's first and final command in the log.
        segment = text[marks[i].end():marks[i + 2].start()]
        observed = [int(f) for f in re.findall(r"RAD_VIEW f=(\d+) ", segment)]
        require([f for f in observed if frame + 2 <= f <= frame + 4] == list(range(frame+2, frame+5)),
                f"{phase}/{label} CSV and render frames out of alignment")
        windows[label] = frame
    results = measure(text, windows)
    for label, sample in results.items():
        sample["live_request"] = probes[label][Route.GROUP]
    return results


def compare(phases):
    baseline = phases["cancel"]["boot"]
    auto = baseline["primary"]
    output = baseline["output"]
    require(output == (2560, 1600) and all(0 < a < b for a, b in zip(auto, output)),
            "need the 2560x1600 control with distinguishable Auto and Native")
    for fixed in (75, 85):
        require(any(abs(a - b * fixed / 100) > 1 for a, b in zip(auto, output)),
                f"Auto and {fixed}% cannot be distinguished at this output")
    for phase in Route.PHASES:
        for label, sample in phases[phase].items():
            scale = sample["live_request"]
            require(output == sample["output"] and baseline["mode"] == sample["mode"],
                    f"{phase}/{label} display or AA changed")
            # Keep measured dimensions intact. A draft changes no live request.
            # Auto must reproduce the measured control, never a guessed percentage.
            actual = sample["primary"]
            if scale == 0:
                ok = actual == auto
            elif scale == 100:
                ok = actual == output
            else:
                ok = all(abs(px - full * scale / 100) <= 1 for px, full in zip(actual, output))
            require(ok, f"{phase}/{label} requested {scale}, measured {actual}, control {auto}")


def verify(profile, logs):
    require(profile.name.startswith("BookRoute-") and profile.parent.name == "Tests" and
            profile.absolute() == profile.resolve(), "private BookRoute profile required")
    require(len(set(path.resolve() for path in logs)) == len(Route.PHASES), "need four distinct logs")
    results = {}
    for phase, path in zip(Route.PHASES, logs, strict=True):
        results[phase] = phase_views(phase, path.read_text(errors="replace"), profile.resolve())
    compare(results)
    return results


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", type=Path)
    parser.add_argument("logs", nargs=4, type=Path, metavar="LOG")
    args = parser.parse_args()
    print(json.dumps(verify(args.profile, args.logs), indent=2))

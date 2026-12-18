"""Review a complete -FieldSpin log. Distances are bone proxies, not skin clearance."""
import argparse
from pathlib import Path
import math
import re


def review(log):
    if "FIELD_WALK PASS" not in log or "FIELD_SPIN COMPLETE" not in log or "FIELD_WALK FAIL" in log:
        raise ValueError("unfinished walk or no return to independent orbit")
    for mode in ("stowed", "held", "raised"):
        samples = [dict(re.findall(r"(\w+)=([^\s]+)", row))
                   for row in re.findall(r"FIELD_SPIN "+mode+r" (.*)", log)]
        if [int(row["i"]) for row in samples] != list(range(1, 121)):
            raise ValueError("missing or duplicate frames in "+mode)

        def series(name):
            values = [float(row[name]) for row in samples]
            if not all(map(math.isfinite, values)):
                raise ValueError("non-finite "+name)
            return values

        yaw, pitch, lag = series("yaw"), series("pitch"), series("lag")
        if any(abs(b-a-(6. if i<60 else -6.))>.01 for i,(a,b) in enumerate(zip(yaw, yaw[1:]),1)) or min(pitch)>-81. or max(pitch)<41.:
            raise ValueError("incomplete turn or tilt in "+mode)
        worst = max(map(abs, lag))
        print(f"{mode}  frames={len(lag)}  peak yaw difference={worst:.2f} deg")
        if worst>12.:
            raise ValueError("body lost the view in "+mode)
        if mode == "stowed":
            continue
        right, left, button = [max(series(name)) for name in ("rCm", "lCm", "button")]
        rise = series("rise")
        print(f"  peak wrist errors R/L={right:.2f}/{left:.2f} cm  index to shutter={button:.2f} cm"
              f"  index above pinky={min(rise):.2f}..{max(rise):.2f} cm")
        if max(right, left)>.5 or button>2. or min(rise)<2. or max(rise)-min(rise)>1.:
            raise ValueError("inspect hand placement in "+mode)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("log", type=Path)
    review(parser.parse_args().log.read_text(encoding="utf-8", errors="replace"))

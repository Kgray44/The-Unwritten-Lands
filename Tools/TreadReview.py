"""Check sound dispatch against supported soles in the Windward ford survey."""
from pathlib import Path
import re
import sys
from FordReview import check


def measure(data, legacy):
    print(check(data))
    if "-SurveyGain" in data or "-LegAudit" not in data or "-CoastAudio" not in data:
        raise ValueError("Need audible, unmuted contact audit")
    if data.count("GENESIS_TREAD ") and legacy:
        raise ValueError("Expected the earlier distance control")
    frames = []
    for section in data.split("GENESIS_FORD +W ")[1:]:
        # End after coming to rest. Match frames within each pass, since UE
        # presents the last three digits of its frame counter.
        block = re.split(r"GENESIS_FORD (?:reset|bank) ", section)[0]
        def trace(pattern):
            return re.findall(r"\]\[\s*(\d+)\]LogTemp: Display: GENESIS_" + pattern, block)
        plants = trace(r"PLANT side=(\d)")
        sounds = trace(r"AUDIO foot=(\d+)")
        steps = trace(r"TREAD t=([\d.]+) side=(\d) cm=([-\d.]+) film=([\d.]+) body=([\d.]+) spray=([\d.]+)")
        if len(plants)<2 or not sounds:
            raise ValueError("Missing plants or audible footsteps")
        if not legacy:
            if len(steps)<2 or [s[0] for s in sounds]!=[s[0] for s in steps]:
                raise ValueError("Missing or doubled sounds")
            last=None
            for f,time,side,depth,film,body,spray in steps:
                if (f,side) not in plants or (last is not None and float(time)-last<.1149):
                    raise ValueError("Unexpected cadence or unsupported plant")
                if not (float(depth)>0. and float(film)>.60 and float(spray)>.025 and
                        0.<=float(body)<=1. and float(spray)<=1.):
                    raise ValueError("Missing wet mix")
                last=float(time)
        frames.extend(min(abs((int(f)-int(p)+500)%1000-500) for p,_ in plants) for f,_ in sounds)
    if not legacy and (max(frames) or len(frames)!=data.count("GENESIS_AUDIO foot=")):
        raise ValueError("Footstep during rest or away from support")
    return frames


if __name__ == "__main__":
    for legacy, filename in zip((True,False),sys.argv[1:],strict=True):
        rows=measure(Path(filename).read_text(errors="replace"),legacy)
        print(f"{Path(filename).stem} {len(rows)} dispatches, nearest plant offsets in frames {rows}")

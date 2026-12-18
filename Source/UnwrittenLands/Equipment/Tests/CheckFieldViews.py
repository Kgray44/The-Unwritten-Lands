"""Verify FieldWalk's optional camera handoff without assuming residency."""
import math
import re
from pathlib import Path
import argparse


def check(source):
    if "FIELD_WALK PASS" not in source or "FIELD_WALK FAIL" in source:
        raise ValueError("Missing a successful single-player route")
    released = set()
    captures = set()
    view = None
    shutters = []
    for line in source.splitlines():
        release = re.search(r"FIELD_VIEW release=(\d+)",line)
        if release:
            released.add(int(release[1]))
            view = None
        match = re.search(r"FIELD_VIEW capture=(\d+) frame=(\d+) frusta=(\d) cut=(\d) ready=(\d) width=(\d+) centre=([\d.]+) fov=([\d.]+)",line)
        if match:
            view = match.groups()
            assert int(view[0]) not in released
            captures.add(int(view[0]))
        lens = re.search(r"FIELD_LENS mm=([\d.]+) horizontal=([\d.]+)",line)
        if lens:
            assert view, "No current intent for this shutter"
            generation,frame,frusta,cut,ready,width,scale,fov = view
            mm,angle = map(float,lens.groups())
            assert int(generation)>0 and int(frame)>0 and int(width)>0
            assert frusta=="1", "Missing committed Free Gaze projection"
            assert cut=="0" or ready=="0", "A cut cannot confirm readiness"
            assert abs(float(fov)-angle)<.06
            assert abs(float(scale)-int(width)*mm/36.)<.002
            assert abs(math.degrees(2.*math.atan(18./mm))-angle)<.06
            shutters.append((int(frame),mm,int(ready)))
            view = None
    assert len(shutters)==source.count("FIELD_PRINT ok=1")>0
    assert captures<=released and len(captures)>=2
    assert len({s[0] for s in shutters})==len(shutters)
    return shutters


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    args = parser.parse_args()
    samples = check(args.log.read_text(encoding="utf-8-sig",errors="replace"))
    print("PASS current and predicted frusta, projection scale and release",samples)
    print("Confirmed readiness responses",sum(row[2]==2 for row in samples))

"""Check both directions of a digital turn and contact continuity in PIE."""
from pathlib import Path
import math
import re
import sys


def check(log):
    if log.count("GENESIS_CONTACT_SURVEY PASS") != 1 or "GENESIS_RILL FAIL" in log:
        raise ValueError("Need one completed -FootSurvey")
    passes = log.split("GENESIS_FORD +W ")[1:]
    if len(passes) != 2:
        raise ValueError("Need both early and late turns")
    results = []
    for route in passes:
        route = route.split("GENESIS_FORD -W ")[0]
        gaps=re.findall(r"GENESIS_AXIS_GAP held=([^ ]+) pending=([^\s]+) chord=(\d)",route)
        if len(gaps)!=route.count("GENESIS_AXIS_GAP") or len(gaps)>1 or any(
                gap!=("0,0","1.000,1.000","1") for gap in gaps):
            raise ValueError("Unexpected movement between keyboard samples")
        matches = re.findall(r"GENESIS_STEER axes=(1,[01]|0,0) direction=([.\d-]+),([.\d-]+) "
                             r"strength=([.\d]+) result=([.\d]+)", route)
        if len(matches)!=route.count("GENESIS_STEER") or sum(row[0]=="0,0" for row in matches)!=len(gaps):
            raise ValueError("Missing post-correction movement sample")
        headings = []
        for axes, forward, right, strength, result in matches:
            angle = math.degrees(math.atan2(float(right), float(forward)))
            expected=1. if axes=="1,0" else math.sqrt(2.)
            if strength != result or abs(float(strength)-expected)>.001 or abs(math.hypot(float(right), float(forward))-1.) > .0002:
                raise ValueError("Input magnitude changed")
            if axes=="0,0" and (not headings or abs(angle-headings[-1])>.02):
                raise ValueError("Release frame did not retain filtered heading")
            if headings and abs(angle-headings[-1]) > 12.:
                raise ValueError(f"Direction snapped from {headings[-1]:.2f} to {angle:.2f}")
            if headings and ((axes=="1,1" and angle<headings[-1]) or (axes=="1,0" and angle>headings[-1])):
                raise ValueError("Turn reversed before target changed")
            headings.append(angle)
        if len(headings)<22 or headings[0]!=0 or not 40.<max(headings)<45. or not 0.<headings[-1]<8.:
            raise ValueError("Incomplete W, W+D, W arc")
        results.append(headings)
    if results[0]!=results[1]:
        raise ValueError("Different early and late turn")
    interval=re.findall(r"GENESIS_FORD continuous=(\d+) peak_rad=([.\d]+)",log)
    if len(interval)!=1 or log.count("GENESIS_FORD idle ")!=6 or log.count("GENESIS_FORD dry ")!=1:
        raise ValueError("Missing stationary or dry observations")
    count,peak=interval[0]
    if int(count)<3000 or not 0.<float(peak)<.17:
        raise ValueError("Unexpected fixed-clock phase increment")
    return f"PASS 2 x {len(results[0])} headings, peak {max(results[0]):.2f} deg, {count} wet intervals, peak {peak} rad"


if __name__=="__main__":
    print(check(Path(sys.argv[1]).read_text(errors="replace")))

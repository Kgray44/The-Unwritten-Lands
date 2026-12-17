"""Compare two EmbodimentStrideView logs at 60 Hz on the static flat course.

Run with -SoleTrace and the same camera flags, adding -EarlierPlant to
the first run. Report cue timing separately from the actual toe motion.
"""
import math
from pathlib import Path
import re
import statistics
import sys

from EmbodimentRoll import read, samples


def load(path, threshold):
    text = Path(path).read_text(encoding="utf-8-sig", errors="replace")
    if any(s in text for s in ("EMBODY_COURSE FAIL", "EMBODY_COURSE DEFER", "LogPython: Error:")):
        raise ValueError("Rejected failed or deferred course")
    if not all(s in text for s in ("EMBODY_COURSE PASS same stride", "skipped_intervals=0",
                                   "-fps=60", "-benchmark", "-SoleTrace")):
        raise ValueError("Need a complete fixed-clock comparison")
    limits = re.findall(r"EMBODY_PLANT threshold_cm=([\d.]+)",text)
    if limits != [f"{threshold:.2f}"]:
        raise ValueError("Missing or incorrect contact height")
    counts = re.findall(r"EMBODY_CADENCE stage=(\d+) near=(\w+) speed=760.0 "
                        r"rate=1.180 min=1.180 plants=(\d+)",text)
    if [(stage,near) for stage,near,n in counts] != [("0","False"),("1","True"),("2","False")]:
        raise ValueError("Speed, cadence or perspective mismatch")
    markers = re.findall(r"EMBODY_PLANT stage=(\d+) foot=(\d+) height_cm=([\d.-]+) xy_cm=([\d.]+)", text)
    if len(markers)<5 or any(float(err)>2. or not -6. <= float(z) <= threshold+.12
                            for stage,foot,z,err in markers):
        raise ValueError("Unconfirmed or high touchdown on flat course")
    frames = read(text)
    events = []
    # The first measured frame after a camera turn can itself carry
    # the confirmed hit. Associate the explicit ray with the immediately
    # preceding sole sample. Never bridge an unobserved camera interval.
    markers_at = {}
    cursor = -1
    for row in text.splitlines():
        if "EMBODY_SOLES " in row:
            cursor += 1
        if "EMBODY_PLANT stage=" in row:
            if cursor < 0 or cursor in markers_at or len(markers_at)>=len(markers):
                raise ValueError("Orphan or duplicate plant")
            markers_at[cursor] = markers[len(markers_at)]
    for i,new in enumerate(frames):
        old = frames[i-1] if i else None
        if old and new[0]==old[0]:
            if abs(new[1]-old[1]-1./60.)>.0001:
                raise ValueError("Missing sole observation")
            if new[3]-old[3]!=int(i in markers_at):
                raise ValueError("Ray hit and contact count disagree")
        if i not in markers_at:
            continue
        stage,foot,z,_ = markers_at[i]
        possible = [side for side in (0,1) if -6. <= new[4][5*side+2] <= threshold+.12]
        if int(stage)!=new[0] or possible!=[int(foot)]:
            raise ValueError("Ambiguous foot")
        height = new[4][5*int(foot)+2]
        if abs(height-float(z))>.02:
            raise ValueError("Ray height and observed flat plane disagree")
        if old and new[3]<=old[3]:
            raise ValueError("Plant did not advance the contact count")
        events.append((int(stage),int(foot),new[1]-frames[0][1],height))
    if not events or [(int(stage),int(foot)) for stage,foot,_,_ in markers]!=[(s,f) for s,f,t,h in events]:
        raise ValueError("Ray hit and contact count disagree")
    peaks = [v[2] for v in samples(frames)]
    if not peaks:
        raise ValueError("No complete tracks")
    print("limit",threshold,"contacts by stage",[int(n) for _,_,n in counts],
          "observed",len(events),"complete",len(peaks),
          "median / max event-relative travel cm",round(statistics.median(peaks),2),round(max(peaks),2))
    return frames, events, [int(n) for _,_,n in counts]


def compare(before,after):
    a,early,counts = before
    b,late,new_counts = after
    if len(a)!=len(b) or counts!=new_counts or len(early)!=len(late):
        raise ValueError("Different coverage or contact counts")
    error = 0.
    for x,y in zip(a,b):
        if x[0]!=y[0] or abs((x[1]-a[0][1])-(y[1]-b[0][1]))>.0001:
            raise ValueError("Different stage or sample timing")
        error = max(error,abs(x[2]-y[2]),*(abs(u-v) for u,v in zip(x[4],y[4])))
    if error>.05:
        raise ValueError(f"Matched pose discrepancy {error:.5f} cm")
    delays = []
    for (s,f,t,z),(stage,foot,now,h) in zip(early,late):
        if (s,f)!=(stage,foot) or not -.0001 <= now-t <= .0501 or h>z+.01:
            raise ValueError("Inconsistent side, order or height")
        delays.append(round(60*(now-t)))
    print("PASS samples",len(a),"max pose delta cm",round(error,5),"cue delays in frames",delays)


if __name__=="__main__":
    if len(sys.argv)!=3:
        raise SystemExit("Supply two complete logs, 7 cm first")
    compare(load(sys.argv[1],7.),load(sys.argv[2],3.15))

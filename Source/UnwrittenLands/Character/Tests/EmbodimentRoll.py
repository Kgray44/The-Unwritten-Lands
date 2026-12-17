"""Read 60 Hz -SoleTrace samples from EmbodimentStrideView. Static runway only.

Compare ankle translation with the change in the ankle-to-ball vector. This
is an animation measurement. The ball socket is not the shoe's contact patch.
"""
from pathlib import Path
import math
import sys


def read(text):
    frames = []
    for row in text.splitlines():
        if "EMBODY_SOLES " not in row:
            continue
        fields = row.split("EMBODY_SOLES ")[1].split()
        stage, when, origin, event = map(float, fields[:4])
        values = list(map(float,fields[4:]))
        if (not all(math.isfinite(x) for x in (stage,when,origin,event,*values))
                or len(values)!=10 or stage not in (0,1,2)):
            raise ValueError("Invalid sprint observation")
        frames.append((stage,when,origin,event,values))
    return frames


def samples(frames):
    for i in range(1,len(frames)-3):
        stage, t, _, count, values = frames[i]
        if (frames[i-1][0] != stage or count != frames[i-1][3]+1 or
                any(row[0] != stage or row[3] != count for row in frames[i+1:i+4])):
            continue
        # An ambiguous double support cannot identify the touching foot.
        candidates = [k for k in (0,5) if -6. <= values[k+2] <= 7.1]
        if len(candidates) != 1:
            continue
        k = candidates[0]
        track = [row[4][k:k+5] for row in frames[i:i+4]]
        if not all(-6. <= toe[2] <= 9. for toe in track):
            continue
        if any(abs(frames[i+j][1]-t-j/60.) > .0001 for j in range(4)):
            raise ValueError("Require four consecutive 60 Hz samples")
        peak = max(math.dist(track[0][:2],p[:2]) for p in track)
        ball = track[-1][0]-track[0][0]
        ankle = track[-1][3]-track[0][3]
        ankle_lift = track[-1][4]-track[0][4]
        yield int(stage), "R" if k else "L", peak, ball, ankle, ball-ankle, ankle_lift


def self_test():
    records = []
    for j in range(-1,4):
        # Planted ball with ankle moving 2 cm and lifting 1 cm per tick.
        records.append((1,j/60.,0.,int(j>=0),[0.,1.,4.,2.*j,10.+j,0.,2.,22.,0.,0.]))
    assert list(samples(records)) == [(1,"L",0.,0.,6.,-6.,3.)]
    for j,row in enumerate(records):
        row[4][0]=2.*j
    assert list(samples(records)) == [(1,"L",6.,6.,6.,0.,3.)]
    records[1][4][7]=3.
    assert not list(samples(records))
    records[1][4][7]=19.
    records[3][4][2]=10.
    assert not list(samples(records))
    records[3][4][2]=4.
    records.pop(3)
    assert not list(samples(records))
    print("PASS roll, translation, ambiguous, lifted and incomplete cases")


if __name__ == "__main__":
    if len(sys.argv) == 1:
        self_test()
    else:
        text = Path(sys.argv[1]).read_text(encoding="utf-8-sig", errors="replace")
        if "EMBODY_COURSE PASS" not in text or "skipped_intervals=0" not in text:
            raise SystemExit("Use a complete fixed-step course")
        accepted = list(samples(read(text)))
        if not accepted:
            raise SystemExit("No unambiguous 50 ms samples")
        print("stage side  peakXY    ballX   ankleX  relativeX  ankleZ  (cm)")
        for stage,side,*values in accepted:
            print(stage,side,"   ",*(f"{x:8.2f}" for x in values))

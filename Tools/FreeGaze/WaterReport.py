"""Compare matched fixed-step shore returns. Never use these samples as frame timings."""
import argparse
import json
import math
from pathlib import Path
import re

LENS = "gradeStart acquire gradeFull gradeEnd acquire gradeFull release gradeEnd".split()


def read(text, mode):
    if re.search(r"GENESIS_WADE (?:FAIL|DEFER)|GAZE_FORD (?:FAIL|INCOMPLETE)|LogPython: Error:|Fatal error|Ensure condition failed",text):
        raise ValueError("Unsuccessful water route")
    for token in ("GENESIS_WADE entered", "GENESIS_WADE deep", "GENESIS_RETURN nearby=",
                  "GENESIS_WADE boots restored", "GENESIS_WADE PASS", "GAZE_FORD third",
                  "GAZE_FORD eye", "GAZE_FORD PASS", "Log file closed,"):
        if text.count(token)!=1:
            raise ValueError("Missing or duplicate "+token)
    if not re.search(r"GAZE_FORD PASS .* mode="+mode+r"$",text,re.M):
        raise ValueError("Wrong camera mode")
    probes = LENS if mode=="lens" else []
    if text.count("GAZE_PROBE ")!=len(probes) or re.findall(r"GAZE_PROBE (\w+) PASS$",text,re.M)!=probes:
        raise ValueError("Unexpected lens probes")
    if probes and not (text.index("GAZE_PROBE gradeFull") < text.index("GENESIS_RETURN nearby=")
                       < text.index("GAZE_PROBE gradeEnd") < text.rindex("GAZE_PROBE acquire")):
        raise ValueError("Lens did not span the shore event")
    digests = set(re.findall(r"GENESIS_ISLAND digest=([a-f0-9]{8}) ",text))
    if len(digests)!=1:
        raise ValueError("Ambiguous Windward scene")
    rows = [[float(x) for x in line.split()] for line in re.findall(r"GAZE_WATER "+mode+r" (.*)",text)]
    if not rows or len(rows)!=text.count("GAZE_WATER ") or any(
            len(r)!=10 or r[0] not in (2,3,4) or not all(map(math.isfinite,r)) or r[8] not in (0,1) or r[9] not in (0,1) for r in rows):
        raise ValueError("Bad water sample")
    if any(not .0164 < b[1]-a[1] < .0169 for a,b in zip(rows,rows[1:])):
        raise ValueError("Not a 60 Hz simulation")
    if not re.fullmatch("2+3+4{65,}", "".join(str(int(r[0])) for r in rows)):
        raise ValueError("Incomplete dry or wet interval")
    # The native shore event precedes the observation. The Wade script
    # may advance stage after that same observation, one sample later.
    cut = text[:text.index("GENESIS_RETURN nearby=")].count("GAZE_WATER ")
    if not 0<cut<len(rows) or rows[cut-1][0]!=3 or rows[cut][0] not in (3,4):
        raise ValueError("Missing samples around the native return")
    if len(rows)<=cut+1 or rows[cut+1][0]!=4 or rows[cut-1][4]>=-120 or rows[cut][4]<10:
        raise ValueError("Shore event did not straddle the deep and dry samples")
    wet = [r for r in rows[:cut] if r[0]==3]
    dry = rows[cut:]
    if (not re.fullmatch("1+0+1+", "".join(str(int(r[8])) for r in wet)) or
            min(r[4] for r in wet)>=-120 or wet[-1][2]-dry[0][2]<=200 or
            any(r[8] for r in dry if r[0]==4) or any(r[4]<10 or r[5]<=200 or abs(r[7]-90.)>.1 or r[9] for r in dry[-5:])):
        raise ValueError("Incorrect perspective or shore restoration")
    if mode=="gaze":
        # Inputs are submitted after the displayed sample. Use the realized
        # position and wardrobe to distinguish a request from a completed V.
        away=next(i for i,r in enumerate(wet) if not r[8])
        back=next(i for i,r in enumerate(wet) if i>away and r[8])
        outward,inward=wet[away:back],wet[back:]
        if (not any(r[5]>200 and not r[9] for r in outward) or
                not any(r[5]<100 and r[9] for r in inward) or
                any(sum(110<r[5]<210 for r in leg)<2 for leg in (outward,inward)) or
                any(abs(b[5]-a[5])>b[6]+.01 for a,b in zip(wet,wet[1:]))):
            raise ValueError("Wet perspective skipped the blend or endpoint")
    if mode=="lens":
        if abs(wet[-1][7]-36)>.1 or abs(dry[3][7]-90)>.1 or abs(min(r[7] for r in dry)-36)>.1:
            raise ValueError("Missing lens release or re-grip")
    elif any(abs(r[7]-90)>.1 for r in rows):
        raise ValueError("Unexpected optical change")
    metrics = dict(wet_samples=len(wet), wet_peak_step_cm=max(r[6] for r in wet),
                   shore_cut_cm=dry[0][6], dry_peak_step_cm=max(r[6] for r in dry[1:]),
                   dry_radius_cm=dry[-1][5], dry_feet_cm=dry[-1][4])
    return digests.pop(),rows,metrics


def compare(runs):
    digest,base,_ = runs["stock"]
    results = {}
    for name,(island,rows,metrics) in runs.items():
        if (island!=digest or len(rows)!=len(base) or
                any(a[0]!=b[0] or a[8]!=b[8] or abs((a[1]-base[0][1])-(b[1]-rows[0][1]))>.001
                    for a,b in zip(base,rows))):
            raise ValueError("Different island, perspective inputs or route cadence")
        error = max(math.dist(a[2:5],b[2:5]) for a,b in zip(base,rows))
        if error>1.:
            raise ValueError("Foot path diverged by more than one centimetre")
        if name=="gaze" and metrics["wet_peak_step_cm"]>=.5*runs["stock"][2]["wet_peak_step_cm"]:
            raise ValueError("Wet movement still resembles the stock snap")
        results[name]=dict(max_path_difference_cm=round(error,3),**metrics)
    return dict(digest=digest,views=results)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for key in ("stock","gaze","lens"):
        parser.add_argument(key,type=Path,nargs="?" if key=="lens" else None)
    logs=vars(parser.parse_args())
    print(json.dumps(compare({k:read(v.read_text(encoding="utf-8",errors="replace"),k)
                              for k,v in logs.items() if v}),indent=2))

"""Free Gaze intact in both arms. Compare the original animated fir with the sightline variant."""
import argparse
import json
import math
from pathlib import Path
import re
from Compare import check_log,measure


def arm(log, enabled):
    text=log.read_text(encoding="utf-8",errors="replace")
    layers=re.findall(r"GENESIS_FLEX layer=1 material=(\S+) wpo=(\d+)",text)
    expected="MI_FirSightline" if enabled else "MI_NaniteNeedles"
    if (layers!=[(expected,"1")] or text.count("Log file closed,")!=1 or
            text.count("GAZE_SIGHT bound enabled=1 wind=island")!=int(enabled) or
            any(error in text for error in ("Failed to compile Material","LogShaderCompilers: Error:",
                     "LogMaterial: Error:","Fatal error","GAZE_TEMPO DEFER"))):
        raise ValueError("Wrong live material, failed route or incompletely closed log")
    world,stop,record=check_log(log,True,True)
    names=re.findall(r"Capture Ended\. Writing CSV to file : .*?/(Profile\(\d+_\d+\)\.csv)",text)
    if len(names)!=1:
        raise ValueError("Require one local profile")
    profile=Path(__file__).resolve().parents[2]/"Saved/Profiling/CSV"/names[0]
    (context,flags,options),timings=measure(profile,True,record,True)
    if not {"gazefircost","gazesettle"}<=flags or ("gazesightline" in flags)!=enabled:
        raise ValueError("Mismatched sightline flags")
    active=[r["active"] for k,r in timings["local_counters"].items()
            if k.lower().split("/")[-1]=="gazesightline"]
    if (enabled and (len(active)!=1 or not 0<active[0]<record[1]-10)) or (not enabled and any(active)):
        raise ValueError("Unexpected sightline activity")
    return (world,context,flags-{"gazesightline"},options),stop,record,timings


def compare(left,right):
    a,x,c,original=left
    b,y,d,trial=right
    if a!=b or math.dist(x,y)>80. or c[0]==d[0]:
        raise ValueError("Different devices, settings, world, routes or repeated profile")
    return dict(original=original,trial=trial)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original_log",type=Path)
    parser.add_argument("trial_log",type=Path)
    args=parser.parse_args()
    print(json.dumps(compare(arm(args.original_log,False),arm(args.trial_log,True)),
                     allow_nan=False,indent=2))

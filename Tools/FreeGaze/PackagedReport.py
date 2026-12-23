"""Validate paired logs and CSV sessions from PackagedCost.ps1. Do not print raw paths or flags."""
import argparse
import json
import math
import re
from pathlib import Path
from statistics import fmean

from Compare import LOCAL, audit, check_capture, check_game_scopes, resolve_work, summary

EVENTS = [(4,"+key W"),(9,"+key LeftShift"),(61,"-key LeftShift"),(62,"-key W"),
          (68,"+key V"),(71,"-key V"),(103,"+key W"),(162,"-key W"),(167,"+key V"),(170,"-key V")]


def once(pattern, text):
    values=re.findall(pattern,text)
    if len(values)!=1:
        raise ValueError("Expected one log entry for "+pattern)
    return values[0]


def read_log(text,trial):
    if (any(bad in text for bad in ("Fatal error","Ensure condition",": Error:","Tracing Screenshot"))
            or text.count("Log file closed,")!=1 or 't.MaxFPS = "60"' not in text
            or text.count("GENESIS_DISCOVERY gaze=active field=ready")!=int(trial)
            or re.findall(r"GENESIS_VIEW first=(\d)",text)!=["1","0"]):
        raise ValueError("Missing or unexpected motion, output or feature state")
    uid=once(r"Capture started\. CSV ID:\s*(\w+)",text).lower()
    count=int(once(r"LogCsvProfiler: Display:\s+Frames : (\d+)",text))
    # Packaged command dispatch logs both the deferred command and its execution.
    commands=[(int(i),cmd) for cmd,i in re.findall(r'CSVEvent "Cmd: Input\.(.*?)" \[Frame (\d+)\]',text)]
    ends=re.findall(r'CSVEvent "Cmd: CsvProfile STOP" \[Frame (\d+)\]',text)
    if count!=205 or ends!=["204","204"] or commands!=[e for e in EVENTS for _ in range(2)]:
        raise ValueError("Unexpected input or CSV boundaries")
    x=float(once(r"\.CameraCachePrivate = .*?POV=\(Location=\(X=([-\d.]+),",text))
    if not 600<x<900:
        raise ValueError("Unexpected forward travel")
    digest=once(r"GENESIS_ISLAND digest=(\w+)",text)
    return uid,count,x,digest


def normalized(command,trial):
    args=command.split()
    required={"-unattended","-renderoffscreen","-windowed","-resx=1280","-resy=720","-csvgpustats",
              "-csvcategories=gpumem","-savetouserdir"}
    if (not required.issubset(args) or args.count("-stockcamera")!=int(not trial)
            or any(s in args for s in ("-benchmark","-deterministic","-freegaze","-fieldcamera","-fivefaces"))
            or any(s.startswith("-fps=") for s in args)):
        raise ValueError("Wrong package or time controls")
    return [s for s in args if s!="-stockcamera" and not s.startswith(("-userdir=","-abslog="))]


def measure(root,tag,trial):
    log=(root/"Evidence"/(tag+".log")).read_text(encoding="utf8",errors="replace")
    uid,count,x,digest=read_log(log,trial)
    path,=(root/"Tests"/tag/"Saved/Profiling/CSV").glob("Profile*.csv")
    with path.open(encoding="utf-8-sig",newline="") as stream:
        header,rows,context,command=check_capture(stream,(uid,count))
        stream.seek(0)
        stats=audit(stream)
    config=normalized(command,trial)
    window=rows[5:-5]
    check_game_scopes(header,window)
    if any(not group or group["n"]!=len(window) for group in stats["times_ms"].values()):
        raise ValueError("Missing frame, thread or GPU data")
    result={k:stats[k] for k in ("mean_hz","low_1pct_hz","over_33_3_ms","over_50_ms",
                                  "elapsed_s","times_ms","gauges")}
    result["x_cm"]=x
    result["local"]={}
    for i,key in enumerate(header):
        if not LOCAL.search(key):
            continue
        data=[float(r[i] or 0.) if i<len(r) else 0. for r in window]
        if not all(v>=0. and math.isfinite(v) for v in data):
            raise ValueError("Invalid local scope")
        if not trial and "gaze" in key.lower():
            raise ValueError("Coordinator present in rollback")
        result["local"][key]=dict(mean=fmean(data),active=sum(v>0. for v in data),**summary(data))
    if trial:
        for name in ("GameThread/GazeResolve","GameThread/GazeSweep"):
            if result["local"].get(name,{}).get("active")!=len(window):
                raise ValueError("Missing camera samples")
        result["residual_ms"]=resolve_work(header,window)
    return uid,(digest,context,config),result


def pair(root,tag):
    stock,baseline,a=measure(root,tag+"-Stock",False)
    normal,trial,b=measure(root,tag+"-Normal",True)
    if stock==normal or baseline!=trial or abs(a["x_cm"]-b["x_cm"])>10.:
        raise ValueError("Unmatched launch, world or path")
    return dict(digest=baseline[0],stock=a,normal=b)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root",type=Path)
    parser.add_argument("run",help="Slot and review prefix, for example 091-FGEyeCostA")
    args=parser.parse_args()
    print(json.dumps(pair(args.root,args.run),indent=2,allow_nan=False))

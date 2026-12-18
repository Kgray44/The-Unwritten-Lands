"""Validate the real native fir binding. Visibility still needs review in the recorded images."""
import argparse
import json
from pathlib import Path
import re
from CrownReport import parse
from FeelReport import observed


def binding(text,mode,enabled):
    if any(word in text for word in ("Failed to compile Material","LogMaterial: Error:",
            "LogShaderCompilers: Error:","LogPython: Error:","Fatal error","Ensure condition failed",
            "GAZE_NEEDLES","GAZE_STEPS FAIL","GAZE_STEPS DEFER")):
        raise ValueError("Rejected run or Python-driven prototype")
    if (text.count("Log file closed,")!=1 or text.count("GAZE_SIGHT bound")!=1 or
            f"GAZE_SIGHT bound enabled={int(enabled)} wind=island" not in text or
            re.findall(r"GENESIS_FLEX layer=1 material=(\S+) wpo=(\d+)",text)!=[("MI_FirSightline","1")] or
            "-GazeReadFir" not in text or "-GazeWriteFir" in text or
            ("-GazeSightline" in text)!=enabled):
        raise ValueError("Missing native mode or shutdown")
    samples=re.findall(r"GAZE_SIGHT sample=(\d+) amount=([\d.]+) maxError=([\d.]+)",text)
    expected=[0,340,415,484,505,636,682,719]+([1259] if mode=="crown" else [])
    if [int(i) for i,_,_ in samples]!=expected or any(float(v)!=int(enabled) for _,v,_ in samples):
        raise ValueError("Missing moving test or unexpected clearing")
    end=re.findall(r"GAZE_SIGHT restored active=(\d+) maxError=([\d.]+)",text)
    if len(end)!=1:
        raise ValueError("Missing restoration")
    n,peak=int(end[0][0]),float(end[0][1])
    if (not 0<=peak<.02 or any(float(e)>peak for _,_,e in samples) or
            n!=((1261 if mode=="crown" else 721) if enabled else 0)):
        raise ValueError("Missing or stale pose")
    return dict(active=n,peak_cm=peak)


def compare(text,base,mode,enabled=True):
    result=binding(text,mode,enabled)
    if "GAZE_SIGHT " in base or "GAZE_NEEDLES " in base:
        raise ValueError("Expected original material reference")
    if mode=="crown":
        a,b=parse(text),parse(base)
        if (a["vertical"] or b["vertical"] or a["mode"]!="trail" or a["mode"]!=b["mode"]
                or a["digest"]!=b["digest"] or a["trees"]!=b["trees"] or a["steps"]!=b["steps"]
                or a["legs"]!=b["legs"]):
            raise ValueError("Different scene, body or overhead camera path")
        shots=a["shots"]
        digest=a["digest"]
    else:
        digest,rows,angles,_=observed(text,"trail")
        control,old,aim,_=observed(base,"trail")
        if digest!=control or rows!=old or angles!=aim:
            raise ValueError("Different movement, camera or pose")
        def film(log):
            shots=[int(n) for n in re.findall(r'Tracing Screenshot "ScreenShot(\d+)" taken with size: 1014 x 550',log)]
            if len(shots)!=600 or shots!=list(range(shots[0],shots[0]+600)):
                raise ValueError("Incomplete film")
            return shots
        shots=film(text)
        film(base)
    return dict(**result,scene=digest,first=shots[0],last=shots[-1])


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("mode",choices=("crown","film"))
    cli.add_argument("log",type=Path)
    cli.add_argument("reference",type=Path)
    cli.add_argument("--disabled",action="store_true")
    args=cli.parse_args()
    print(json.dumps(compare(args.log.read_text(encoding="utf8",errors="replace"),
                             args.reference.read_text(encoding="utf8",errors="replace"),
                             args.mode,not args.disabled)))

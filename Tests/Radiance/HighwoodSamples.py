"""Paired moving foliage. Temporal change includes actual motion and history."""
import argparse
import csv
import re
from pathlib import Path
import numpy as np
from PIL import Image
from ReadShelter import matched
from HighwoodMatrix import dispatch


def verify(root,key,requested):
    log=(root/"Evidence"/f"Height179{key}.log").read_text(encoding="utf8",errors="replace")
    assert "LogExit: Exiting" in log and not re.search("Ensure condition failed|Fatal error|: Error:",log)
    assert "HIGHWOOD_READY revision=1 tops=3608 base=8594" in log
    trees=re.findall(r"(?:AGE_ROW arm=5|HIGHWOOD_ROW) .*",log)
    aims=re.findall(r"LIFT_AIM pos=(.*)",log)
    lens=[s for s in re.findall(r"RAD_LENS (f=.*)",log) if 940<=int(s.split()[0][2:])<=1392]
    assert len(trees)==12530 and len(aims)==2 and len(lens)>=18
    spp,fog,mode,cost=dispatch(log,key)
    assert (spp,fog,mode)==(requested,1,0)
    assert re.search(fr"ShelterSamples={requested}\b",log)
    pp=[s for s in re.findall("WOOD_PP f=.*",log) if 940<=int(s.split()[1][2:])<=1392]
    assert len(pp)>=18 and all("leak=0.0000" in s and "hw=1" in s for s in pp)
    frames=[s for s in re.findall(r"RAD_VIEW f=.*",log) if 1350<=int(s.split()[1][2:])<=1373]
    assert len(frames)==24 and all("primary=0,0,1600,900 " in s and "cut=0" in s and "hdr=0 " in s for s in frames)
    history=[re.search(r"jitter=(\S+)",s)[1] for s in frames]
    folder=root/"Tests"/f"BookRoute-Height179{key}"/"Saved"
    file,=(folder/"Profiling/CSV").glob("*.csv")
    with file.open(encoding="utf-8-sig") as stream:
        table=list(csv.DictReader(stream))[:-2]
    base=next(i for i,r in enumerate(table) if "Input.+key W" in r["EVENTS"])-951
    skip=[i for i,r in enumerate(table) if "Shot" in r["EVENTS"] or "Input." in r["EVENTS"]]
    ms=[float(r["GPUTime"]) for i,r in enumerate(table) if 957<=i-base<1080 and all(abs(i-j)>3 for j in skip)]
    assert len(ms)>90 and min(ms)>0
    paths=sorted((folder/"Screenshots/WindowsEditor").glob("ScreenShot*.png"))
    assert len(paths)==34
    boxes=[(690,570,1290,836),(0,40,330,367)]
    rows=[[] for _ in boxes]
    for p in paths[10:]:
        with Image.open(p) as im:
            assert im.size==(1600,900)
            for box,row in zip(boxes,rows):
                row.append(np.asarray(im.crop(box).convert("L"),dtype=np.float32))
    print(key,"GPU",len(ms),np.round(np.percentile(ms,[50,95]),3),"scene, sun, mist, denoise",cost)
    for box,row in zip(boxes,rows):
        pixels=np.stack(row)
        delta=abs(np.diff(pixels,axis=0))
        rapid=abs(np.diff(pixels,axis=0,n=2))
        print(box,"meanY, delta, >10%, second diff, spatial",np.round(
            [pixels.mean(),delta.mean(),100*(delta>10).mean(),rapid.mean(),abs(np.diff(pixels,axis=2)).mean()],3))
    return (trees,aims,lens),history


if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("root",type=Path)
    cli.add_argument("keys",nargs="+")
    args=cli.parse_args()
    assert len(args.keys) in (2,3)
    runs=[verify(args.root,k,j) for k,j in zip(args.keys,(1,2,4))]
    assert all(matched(runs[0][0],run) and history==runs[0][1] for run,history in runs[1:])
    print("Matched optics, trees, commands and jitter")

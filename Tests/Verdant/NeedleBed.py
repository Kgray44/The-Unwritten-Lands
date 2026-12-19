"""Pair the dry-understory study with the original forest survey."""
from pathlib import Path
import re
import sys
from urllib.request import url2pathname
from urllib.parse import urlsplit

import numpy as np
from PIL import Image

from CoveDetail import capture, summary
from ForestWalk import walk
from Roam import audit, shade_receipt


def timing(log):
    folder=log.parents[1]/"Tests"/("BookRoute-"+log.stem)/"Saved/Profiling/CSV"
    result=[]
    for csv in folder.glob("*.csv"):
        with csv.open(encoding="utf-8-sig") as stream:
            header,frames,_=capture(stream)
        if len(frames)<1461 or "CsvExecCommand : Shot" not in frames[1446][0]:
            continue
        rows=frames[1407:1443]
        assert len(rows)==36 and not any("Shot" in row[0] for row in rows)
        result.append([round(summary([float(r[header.index(k)]) for r in rows])["p95"],3)
                       for k in ("FrameTime","GPUTime")])
    values,=result
    return values


def read(log,trial):
    data=log.read_text(errors="replace")
    assert ("-WoodlandShade" in data)==trial and "-WoodlandSample" in data
    receipt=walk(log)
    assert audit(log)==receipt["eyes"] and len(receipt["eyes"])==(15 if trial else 13)
    text=data.split("VALLEY_GENESIS recipe=8")[1].split('CsvExecCommand : Shot" [Frame 820]')[0]
    n,groups=re.findall(r"LANDSCAPE ready trees=\d+ total=(\d+) groups=(\d+)",text)[0]
    added=0
    if trial:
        (added,space,ticks),=re.findall(r"WILDWOOD_DRIFTS proposed=\d+ added=(\d+) ids=\w+ bytes=(\d+) ticks=(\d+)",text)
        added=int(added)
        assert 0<int(ticks)<=48 and 0<int(space)<2*1024*1024
        print("Extra ticks, bytes",ticks,space)
        for field in ("WILDWOOD_DRIFTS proposed=","WILDWOOD_SHADE code=503",
                      "Young_ForkedFan total=","form=Nursery_SpruceSeedling"):
            try:
                shade_receipt(data.replace(field,"invalid"),receipt["digest"])
            except AssertionError:
                continue
            raise AssertionError(field)
    markers=("RIVER film","CANOPY parents","FLOOR roots","FORM code","CROWNS slot","HERB code","YOUNG code",
             "LOWBUSH mesh","EXTRA layer","REGROWTH proposed","COPSE proposed","SCARPS accepted","FOREST digest")
    prior=[]
    for marker in markers:
        values=re.findall("WILDWOOD_"+marker+r"=[^\r\n]+",text)
        assert values,marker
        prior.extend(re.split(r" (?:placement|work|submit)_ms=",v)[0] for v in values)
    print(log.stem,"stand p95 frame/GPU",timing(log),"ms")
    print(re.search(r"WILDWOOD_REGROWTH [^\r\n]+",text)[0])
    return receipt, (sorted(prior),int(n)-added,int(groups)-4*trial)


def image_at(run,frame):
    path=url2pathname(urlsplit(run["views"][frame]).path)
    with Image.open(path) as picture:
        return np.asarray(picture.convert("RGB"),dtype=np.int16)


def compare(before,after):
    left,a=read(before,False)
    right,b=read(after,True)
    assert left["poses"]==right["poses"] and left["eyes"][:-1]==right["eyes"][:12]
    assert left["eyes"][-1][1]==right["eyes"][-1][1]=="0"
    assert a==b,(set(a[0])^set(b[0]),a[1:],b[1:])
    for i,name in enumerate(left["sites"],start=2):
        first=1120+88*i+63
        x,y=[image_at(right,f)-image_at(left,f) for f in (first,first+14)]
        # Persistent same-channel changes. Includes all dynamic scene differences.
        changed=(((x>=12)&(y>=12))|((x<=-12)&(y<=-12))).any(axis=-1)
        print(name,"paired difference %",round(100*float(changed.mean()),3))
    print("PASS registered approach, survey, three prior layers and independent drifts")


if __name__=="__main__":
    if len(sys.argv)==2:
        read(Path(sys.argv[1]),False)
    else:
        compare(*map(Path,sys.argv[1:]))

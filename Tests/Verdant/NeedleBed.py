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
from Stride import grass_receipt


def timing(log,sites):
    folder=log.parents[1]/"Tests"/("BookRoute-"+log.stem)/"Saved/Profiling/CSV"
    result=[]
    for csv in folder.glob("*.csv"):
        with csv.open(encoding="utf-8-sig") as stream:
            header,frames,_=capture(stream)
        if len(frames)<1461 or "CsvExecCommand : Shot" not in frames[1446][0]:
            continue
        samples={}
        for index,name in enumerate(sites,start=2):
            # The first image follows the lens reading by one frame. Use
            # identical settled windows before that image, excluding ReadEye.
            first=1120+88*index+63
            assert "CsvExecCommand : Shot" in frames[first-1][0]
            rows=frames[first-39:first-3]
            assert len(rows)==36 and not any("Shot" in row[0] for row in rows)
            samples[name]=tuple(round(summary([float(r[header.index(k)]) for r in rows])["p95"],3)
                                for k in ("FrameTime","GPUTime"))
        result.append(samples)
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
                      "Young_ForkedFan total=","WILDWOOD_SHADE code=414 form="):
            try:
                shade_receipt(data.replace(field,"invalid"),receipt["digest"])
            except AssertionError:
                continue
            raise AssertionError(field)
    brakes="-WoodlandBrakes" in data
    if brakes:
        (extra,space,ticks),=re.findall(r"WILDWOOD_BRAKES proposed=\d+ added=(\d+) ids=\w+ bytes=(\d+) ticks=(\d+)",text)
        assert 0<int(ticks)<=96 and 0<int(space)<4*1024*1024
        added+=int(extra)
        for field in ("WILDWOOD_BRAKES proposed=","WILDWOOD_COLONY code=441","WILDWOOD_COLONY code=504"):
            try:
                shade_receipt(data.replace(field,"invalid"),receipt["digest"])
            except (AssertionError,ValueError):
                continue
            raise AssertionError(field)
    markers=("RIVER film","CANOPY parents","FLOOR roots","FORM code","CROWNS slot","HERB code","YOUNG code",
             "LOWBUSH mesh","EXTRA layer","REGROWTH proposed","COPSE proposed","SCARPS accepted","FOREST digest")
    prior=[]
    for marker in markers:
        values=re.findall("WILDWOOD_"+marker+r"=[^\r\n]+",text)
        assert values,marker
        prior.extend(re.split(r" (?:placement|work|submit)_ms=",v)[0] for v in values)
    receipt["settled"]=timing(log,receipt["sites"])
    print(log.stem,"stand p95 frame/GPU",receipt["settled"]["Stand"],"ms")
    print(re.search(r"WILDWOOD_REGROWTH [^\r\n]+",text)[0])
    return receipt, (sorted(prior),int(n)-added,int(groups)-4*(trial+brakes))


def image_at(run,frame):
    path=url2pathname(urlsplit(run["views"][frame]).path)
    with Image.open(path) as picture:
        return np.asarray(picture.convert("RGB"),dtype=np.int16)


def short_grass(data):
    """Count unique installed tiles once, including cached reinstalls."""
    assert "-WoodlandShortGrass" in data and "-WoodlandShade" in data
    display,granted=grass_receipt(data)
    assert display=="SM_Marram"
    tiles={}
    times=[]
    for key,n,changed,residual,cost in re.findall(
        r"WILDWOOD_SHORT tile=(-?\d+,-?\d+) n=(\d+) shorter=(\d+) heel_cm=([.\d]+) valid=1 work_ms=([.\d]+)",data):
        pair=int(n),int(changed)
        assert 0<=pair[1]<=pair[0] and float(residual)<.00001
        assert tiles.setdefault(key,pair)==pair
        times.append(float(cost))
    assert len(times)==data.count("WILDWOOD_SHORT ")==data.count("WILDWOOD_GRASS ")
    assert {k:str(v[0]) for k,v in tiles.items()}=={k:v[0] for k,v in granted.items()}
    assert any(x[1] for x in tiles.values()) and any(not x[1] for x in tiles.values())
    print("Installed unique plants / shortened / tiles / admissions / p95 & max ms",
          sum(v[0] for v in tiles.values()),sum(v[1] for v in tiles.values()),len(tiles),len(times),
          round(summary(times)["p95"],4),max(times))


def compare(before,after):
    data=after.read_text(errors="replace")
    short="-WoodlandShortGrass" in data
    brakes="-WoodlandBrakes" in data
    control=before.read_text(errors="replace")
    bristle="-WoodlandBristle" in data
    assert "-WoodlandBristle" not in control
    assert ("-WoodlandBrakes" in control)==(bristle and brakes)
    assert ("-WoodlandShortGrass" in control)==((brakes or bristle) and short)
    left,a=read(before,short or brakes or bristle)
    right,b=read(after,True)
    if short:
        short_grass(data)
    if (brakes or bristle) and short:
        short_grass(control)
        assert grass_receipt(data)==grass_receipt(control)
    if bristle:
        ranks=lambda text:re.findall(r"REGION_PLANT mesh=SM_\w+ displayed=(\d+) rank=([0-9a-f]{8})",text)
        assert ranks(control)==ranks(data)
    if short or brakes or bristle:
        assert left["eyes"]==right["eyes"] and left["sites"]==right["sites"]
    assert left["poses"]==right["poses"] and left["eyes"][:12]==right["eyes"][:12]
    assert left["eyes"][-1][1]==right["eyes"][-1][1]=="0"
    assert a==b,(set(a[0])^set(b[0]),a[1:],b[1:])
    for i,name in enumerate(left["sites"],start=2):
        first=1120+88*i+63
        x,y=[image_at(right,f)-image_at(left,f) for f in (first,first+14)]
        # Persistent same-channel changes. Includes all dynamic scene differences.
        changed=(((x>=12)&(y>=12))|((x<=-12)&(y<=-12))).any(axis=-1)
        print(name,"paired difference %",round(100*float(changed.mean()),3),
              "p95 frame/GPU ms",left["settled"][name],right["settled"][name])
    for name in right["sites"][len(left["sites"]):]:
        print(name,"new hold p95 frame/GPU ms",right["settled"][name])
    print("PASS registered approach, survey, three prior layers and independent drifts")


if __name__=="__main__":
    if len(sys.argv)==2:
        read(Path(sys.argv[1]),False)
    else:
        compare(*map(Path,sys.argv[1:]))

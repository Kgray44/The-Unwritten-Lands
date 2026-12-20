"""Inspect one private single-view light interval, separating registered keys from active light."""
import argparse
from collections import defaultdict
import json
from pathlib import Path
import re

import Motion


def series(text,first,last):
    if not 0<first<=last or last-first>=3200 or re.findall(r"RAD_STOP pending=(\d+)",text)!=["0"]:
        raise ValueError("need a bounded interval of a closed review")
    expected={f for f in range(first,last+1) if f%24==1}
    frames=defaultdict(lambda:defaultdict(list))
    for label,body in re.findall(r"\bRAD_(FIELD|SUN|METER|CLOUD|VIEW|FOG) ([^\r\n]+)",text):
        fields=[t.split("=",1) for t in body.split() if "=" in t]
        row=dict(fields)
        f=int(row["f"])
        if f not in expected:
            continue
        if len(fields)!=len(row):
            raise ValueError(f"duplicate field on {label}")
        frames[f][label].append(row)
    if not expected or set(frames)!=expected:
        raise ValueError("no or incomplete field sample window")
    result=[]
    key=None
    for f in sorted(expected):
        data=frames[f]
        if any(len(data[k])!=1 for k in ("FIELD","METER","VIEW")):
            raise ValueError(f"missing or ambiguous view at {f}")
        field,meter,view=(data[k][0] for k in ("FIELD","METER","VIEW"))
        if key is None:
            key=int(view["key"])
        if not key or int(view["key"])!=key or int(meter["key"])!=key or view["cut"]!="0":
            raise ValueError(f"view change at {f}")
        for k in ("FOG","SUN","CLOUD"):
            if not len(data[k])==int(field[k.lower()+"s"])==len({int(v["id"]) for v in data[k]}):
                raise ValueError(f"incomplete component set {f}/{k}")
        def number(v):
            return Motion.numbers(v,1)[0]
        lights={}
        for light in data["SUN"]:
            index=int(light["index"])
            if index not in (0,1) or index in lights or light["island"] not in ("0","1"):
                raise ValueError(f"ambiguous atmosphere index at {f}")
            power=number(light["intensity"])
            if power<0:
                raise ValueError("negative key")
            lights[index]=dict(intensity=power,island=bool(int(light["island"])),
                               elevation=-number(light["pitch"]),cloud_shadow=light["cloudShadow"]=="1")
        # A map light using index 1 is not necessarily AIsland's moon.
        active={i for i,l in lights.items() if l["intensity"]>0}
        if 1 in active and not lights[1]["island"]:
            phase="other_secondary"
        else:
            phase={(): "unlit_keys", (0,): "sun", (1,): "moon", (0,1): "mixed"}[tuple(sorted(active))]
        clouds=[c for c in data["CLOUD"] if c["windward"]=="1"]
        if len(clouds)>1:
            raise ValueError(f"ambiguous Windward sky at {f}")
        layer=None
        if clouds:
            c=clouds[0]
            if any(c[k] not in ("0","1") for k in ("hasCover","hasDensity")):
                raise ValueError("invalid scalar presence flag")
            layer=dict(cover=number(c["cover"]) if c["hasCover"]=="1" else None,
                       density=number(c["density"]) if c["hasDensity"]=="1" else None)
        result.append(dict(f=f,phase=phase,lights=lights,layer=layer,eye_gain=number(view["exposure"]),
                           submitted_meter={k:number(meter[k]) for k in
                                            ("method","low","high","up","down","localShadow","gammaW")}))
    return result


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log",type=Path)
    cli.add_argument("first",type=int)
    cli.add_argument("last",type=int)
    args=cli.parse_args()
    report=series(args.log.read_text(encoding="utf-8-sig",errors="replace"),args.first,args.last)
    print(json.dumps(report,indent=2,allow_nan=False))

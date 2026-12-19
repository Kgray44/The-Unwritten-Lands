"""Replay one actual limb at a time in calm air. Use only with -UnderbrushWitness.
Reports isolated DXC-folded offsets, never visibility or live GPU motion.
"""
import math
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

from CheckUnderbrush import brush, original, probe


def samples(lines, active):
    for line in lines:
        if "UNDERBRUSH_STEP " not in line:
            continue
        pairs = line.split("UNDERBRUSH_STEP ",1)[1].split()
        row = dict(p.split("=",1) for p in pairs)
        def numbers(key, n):
            v = tuple(map(float,row[key].split(",")))
            if len(v)!=n or not all(map(math.isfinite,v)):
                raise ValueError(key)
            return v
        if int(row["live"])!=active or (active and int(row["shape"])!=1):
            raise ValueError("Material or primitive mismatch")
        if not (0<int(row["legs"])<=8 and 0<=int(row["marks"])<=8 and 1<=int(row["n"])<=360):
            raise ValueError("Invalid frame")
        cls = int(row["class"])
        foot,shape,axes = numbers("foot",6),numbers("form",5),numbers("frame",9)
        if (cls not in (1,2,3) or min(shape[:3])<=0 or not 0<foot[3]<=1. or
                not .99<math.hypot(*foot[4:])<1.01 or not 0<float(row["response"])<=1. or
                not 0<=float(row["grid"])<=1. or not 0<=float(row["wet"])<=1.):
            raise ValueError("Invalid live input")
        bias = numbers("bias",3)
        if not all(.45<=b<=1.50 for b in bias):
            raise ValueError("Unexpected biome response")
        row["distance"] = math.hypot(*foot[:2])
        row["args"] = dict(stem=cls,shape=shape[:3],axes=axes,bias=bias,feet=(foot,),centre=shape[3:],
                           response=float(row["response"]),wet=float(row["wet"]))
        yield row


def replay(log, compiler, active):
    with Path(log).open(encoding="utf-8",errors="replace") as f:
        records = list(samples(f,active))
    if not records:
        raise ValueError("No nearby recipients during grounded steps")
    if active and not any(float(row["grid"])>0 for row in records):
        raise ValueError("No active regional field during observed steps")
    with TemporaryDirectory() as d:
        for cls in "123":
            group = [r for r in records if r["class"]==cls]
            print("class",cls,"samples",len(group))
            for outer in (False,True):
                eligible = [r for r in group if (r["distance"]>=40)==outer]
                if not eligible:
                    continue
                # Rank by distance to the anchor, independently of shader output.
                row = min(eligible,key=lambda r:r["distance"])
                stock,trial = (probe(Path(d),compiler,code,**row["args"]) for code in (original,brush.MOTION))
                print("  step",row["n"],row["mesh"],"leg cm %.2f"%row["distance"],
                      "isolated axis tip %.3f -> %.3f cm"%(math.hypot(*stock),math.hypot(*trial)))
    print("Recorded contact inputs only. Inspect the matched walk for actual visible response.")


if __name__=="__main__":
    if len(sys.argv)!=4 or sys.argv[3] not in ("control","active"):
        raise SystemExit("BrushWitness.py walk.log dxc.exe control|active")
    replay(sys.argv[1],sys.argv[2],sys.argv[3]=="active")

# Actual 118 1280 x 720 scripted holds. Verify eye rank and the lifted
# target using the integrated row, then report ground and station data.
from pathlib import Path
import csv
import math
import re
import sys


def scramble(x):
    x &= 0xffffffff
    x = ((x ^ (x >> 16))*0x7feb352d) & 0xffffffff
    x = ((x ^ (x >> 15))*0x846ca68b) & 0xffffffff
    return x ^ (x >> 16)


def cm(x):
    return math.floor(x*100+.5)


def inspect(log, path):
    text = log.read_text(encoding="utf8", errors="replace")
    with path.open() as stream:
        rows = [{k:float(v) for k,v in r.items()} for r in csv.DictReader(stream)]
    for label, low in [("Juvenile",441),("Wetland",431)]:
        accepted = [p for p in rows if low <= p["Code"] < low+4]
        sig = 14695981039346656037
        for p in accepted:
            for field in ("Id","Code"):
                sig = ((sig ^ int(p[field])) * 1099511628211) & 0xffffffffffffffff
        assert re.search(r"WILDWOOD_EXTRA layer="+label+r" proposed=\d+ "+
                         f"added={len(accepted)} ids={sig:016x}", text), label
    for kind, code, offset in (("Juvenile_CandleFir",441,.26),("Juvenile_BowHemlock",443,.26),
                               ("Wetland_SoftRush",431,.26),("Wetland_Bluejoint",434,.43)):
        view = re.search(r"REGION_PLANT mesh=SM_"+kind+r" displayed=(\d+) rank=(\w+).*?"
                         r"REGION_EYE digest=(\w+) detached=1 xyz=(\S+) direction=(\S+)",text,re.S)
        assert view,kind
        count, rank, digest, xyz, angles = view.groups()
        x,y,z = [float(a)*.01 for a in xyz.split(",")]
        pitch,yaw = map(math.radians,map(float,angles.split(",")))
        target = x+1.46*math.cos(yaw),y+1.46*math.sin(yaw),z+1.46*math.tan(pitch)-offset
        form = [p for p in rows if p["Code"]==code]
        assert len(form)==int(count)
        near = [p for p in form if math.dist(target,[p[k] for k in "XYZ"])<.0002]
        assert len(near)==1, (kind,target)
        r,=near
        key = scramble(int(digest,16) ^ cm(r["X"]) ^ scramble(cm(r["Y"])))
        assert key==int(rank,16), (kind,hex(key),rank)
        print(path.stem,kind, int(r['Id']), *(round(r[k],5) for k in "XYZ"),
              f"residual {1000*r['Residual']:.3f} mm")


if __name__=="__main__":
    for route, seed in [("SaplingsA",204),("MarginsA",232)]:
        inspect(Path(sys.argv[1])/f"118-WildwoodWalk{route}.log",Path(sys.argv[2])/f"Margins{seed}.csv")

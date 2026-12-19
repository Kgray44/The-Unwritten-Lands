"""Verify the frozen stand and floor captures at menu entry and return."""
from pathlib import Path
import re
import sys
import math
import zlib

from Cove import audit
from CoveDetail import read

def water(visit, fields):
    # Only the known 1166 Cove collar is allowed to report moving coastal water.
    assert "VALLEY_READY recipe=8 available=1 producer=54530103 digest=13780f7c" in visit
    points = re.findall(r"COVE_SWASH x=(-?\d+) y=(-?\d+) floor_cm=(\S+)", visit)
    assert visit.count("COVE_SWASH ") == len(points) == int(fields["wet"])
    stream = bytearray([1]) * (57 * 57)  # ContactKind::Dry
    for x, y, z in points:
        x, y, z = int(x), int(y), float(z)
        assert 44 <= x <= 100 and -4 <= y <= 52 and math.isfinite(z) and z < 120
        i = (y + 4) * 57 + x - 44
        assert stream[i] == 1
        stream[i] = 2  # ContactKind::Wet
    assert f"{zlib.crc32(stream):08x}" == fields["water"]


def inspect(log):
    text=log.read_text(errors="replace")
    assert "-CoveSupports" in text and "-CoveWest" not in text
    assert "COVE_STOCK" not in text and "COVE_SUPPORTS rejected" not in text
    assert text.count("COVE_SUPPORTS ")==2
    evidence=[]
    for visit in text.split("VALLEY_GENESIS recipe=8")[1:]:
        line,=re.findall(r"COVE_SUPPORTS ([^\r\n]+)",visit)
        d=dict(field.split("=",1) for field in line.split())
        assert visit.index("VALLEY_PILOT proxies=23")<visit.index("COVE_SUPPORTS")<visit.index("VERDANT_ARRIVAL placed=1")
        assert "LANDSCAPE ready trees=5395 total=13015 groups=24 " in visit
        # Original and additional trees, both rock groups, all submitted
        # plant rows (including the 872 herbs). Count early prefixes once.
        assert int(d["read"])==5395+28+1542+1032+13015 and d["stand_only"]=="1"
        assert int(d["boxes"])==sum(int(d[k]) for k in ("stones","trunks","retained","trees","herbs"))
        assert 0<int(d["scarps"])<=int(d["retained"]) and 0<int(d["boxes"])<=2048
        assert d["contacts"]=="3249" and 0<=int(d["wet"])<=3249
        assert 0<=float(d["max_cm"])<=1.e-6 and 0<float(d["grade"])<10
        assert all(int(d[k],16)>0 for k in ("shape","floor"))
        assert 0<int(d["visits"])<=160
        water(visit, d)
        print(line)
        evidence.append({k:v for k,v in d.items() if k not in ("visits","work_ms","peak_ms","water","wet")})
    assert len(evidence)==2 and evidence[0]==evidence[1]

if __name__=="__main__":
    if not __debug__ or len(sys.argv)!=3:
        raise SystemExit("Supply the ordinary and instrumented menu logs with assertions enabled")
    a,b=map(Path,sys.argv[1:])
    assert "-CoveSupports" not in a.read_text(errors="replace")
    inspect(b)
    audit(b,"menu",True)
    assert read(a,True)==read(b,True)
    print("PASS matched stand coverage, local contact grid, walk and return. External coverage and terrain change excluded.")

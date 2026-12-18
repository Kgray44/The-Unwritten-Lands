"""Validate one private -WildsRabbit log. Camera visibility needs frame review."""
from pathlib import Path
import re
import sys

log=Path(sys.argv[1]).read_text(encoding="utf8",errors="replace")
assert "WILDS_CHASE done" in log and not any(tag in log for tag in
    ("WILDS_ROUTE FAIL","WILDS_ROUTE DEFER","Fatal error:","Assertion failed:","Ensure condition failed"))
route=log.split("WILDS_CHASE start ",1)[1].split("WILDS_CHASE done",1)[0]
outbound,reverse=route.split("WILDS_CHASE reverse ",1)

def fields(line):
    return {k:float(v) for k,v in re.findall(r"(\w+)=([-\d.]+)",line)}

def point(f,tag=""):
    return complex(f[tag+"x"],f[tag+"y"])

site=point(fields(route.splitlines()[0]))
browse=None
if "WILDS_CHASE browse" in reverse:
    reverse,browse=reverse.split("WILDS_CHASE browse",1)
keys=set()
for leg,stage,count in ((outbound,"pursuit",144),(reverse,"reverse",48)):
    frames=[fields(line) for line in leg.splitlines() if f"WILDS_STEP stage={stage} " in line]
    assert [f["i"] for f in frames]==list(range(count))
    bounds=[fields(line) for line in leg.splitlines() if "WILDS_BOUND " in line]
    bounds=[b for b in bounds if b["escape"] and abs(point(b)-site)<.2 and b["choices"]]
    keys.update(int(b["key"]) for b in bounds)
    assert len(bounds)>=3,(stage,bounds)
    assert max(b["choices"] for b in bounds)>=2
    assert all(.1<abs(point(b,"a")-point(b,"b"))<=180.1 for b in bounds)
    first=frames[0]
    if stage=="reverse":
        assert abs(point(first)-point(first,"b"))<155.
        assert abs(point(bounds[0],"a")-point(first,"b"))<110.
    else:
        assert abs(point(first)-point(frames[-1]))>1200.
    # Compare the leg to the closest recorded pawn position. Do not
    # confuse movement by the walker with movement toward that walker.
    for b in bounds:
        sample=min(frames,key=lambda f:abs(f["t"]-b["clock"]))
        if abs(sample["t"]-b["clock"])>.06:
            continue
        delta=point(b,"b")-point(b,"a")
        toward=point(sample)-point(b,"a")
        assert (delta.conjugate()*toward).real/abs(delta)<25., (stage,b)
    travelled=sum(abs(point(a,"b")-point(b,"b")) for a,b in zip(frames,frames[1:]))
    assert travelled>400., (stage,travelled)
    print(stage,len(bounds),"escape legs, travel cm",round(travelled,1))
assert len(keys)==1
assert not any(f"WILDS_BLOCKED key={k} " in route for k in keys)
print("PASS repeated escape and reversal on the same rabbit. Inspect footage separately.")
if "-WildsBrowse" in log or browse is not None:
    assert browse
    live=[fields(line) for line in browse.splitlines() if "WILDS_STEP stage=browse " in line]
    assert len(live)==672
    assert max(abs(point(f)-point(live[0])) for f in live)<8., "observer moved"
    moves=[fields(line) for line in browse.splitlines() if "WILDS_BOUND " in line]
    feed=[b for b in moves if int(b["key"]) in keys and b["escape"]==0
          and live[-1]["t"]-b["clock"]>.55]
    assert len(feed)>=2,"missing independent feeding bouts"
    center=point(feed[0],"a")
    assert abs(center-site)>60.,"animal returned to original site"
    for i,b in enumerate(feed):
        end=point(b,"b")
        assert abs(end-site)>59.9 and abs(end-center)<=600.1
        assert 71.9<abs(end-point(b,"a"))<137.1
        if i:
            assert abs(end-point(feed[i-1],"a"))>59.9
        assert any(abs(point(f,"b")-end)<1. and .46<f["t"]-b["clock"]<1.1 for f in live)
    print("PASS new resting area, independent browsing after pursuit, moves",len(feed))

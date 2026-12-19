"""Validate raw Windward station receipts. Never compare unmatched camera frames."""
from pathlib import Path
import csv
import math
import re
import statistics
import sys

SCENES = ("V01", "V02", "V03", "V04", "V05", "V01-slope", "V05-strata", "V02-path")
WINDOWS = tuple(range(0,97,8))


def audit(logfile):
    log = Path(logfile)
    saved = log.parents[1]/"Tests"/log.stem/"Saved"
    text = log.read_text(errors="replace")
    assert "GENESIS_ISLAND digest=84a44bd3" in text and "LANDSCAPE ready" in text
    assert text.index("LANDSCAPE ready") < text.index("VALLEY_BEGIN")
    assert "VALLEY PASS" in text and "Log file closed" in text
    river, = re.findall(r"VERDANT_RIVER PASS (.+?) ms=", text)
    assert "VERDANT_RIVER FAIL" not in text
    print(river)
    sections = re.findall(r"VALLEY_FORD step=(\d+) segment=(\d+) wet=(\d+) cm=([^\r\n]+)",text)
    assert [row[0] for row in sections] == ["0","48","96"]
    for _,_,wet,data in sections:
        row = [list(map(float,cell.split(","))) for cell in data.split()]
        assert len(row)==41 and sum(len(s)==5 for s in row)==int(wet)>0
        assert all(len(s) in (1,5) and all(map(math.isfinite,s)) for s in row)
        assert len(row[0])==len(row[-1])==1
    river = (river,sections)
    assert not re.search("Fatal error|: Error:|Ensure condition failed|VALLEY FAIL", text)
    if "-TerraTrial" in text:
        site = re.search(r"VERDANT_SITE trees=(\d+) stones=(\d+) scarp=0 revision=1", text)
        assert site, "site occupied"
        assert f"exclusions={sum(map(int,site.groups()))} " in text
        assert re.search(r"TERRA V05 digest=84a44bd3 exclusions=\d+ verts=[1-9]\d* tris=[1-9]\d*",text), "outcrop absent"
    else:
        assert "TERRA V05" not in text
    if "-ShingleTrial" in text:
        assert re.search(r"VERDANT_BANK trial=1 groups=[1-9]\d* ford=[1-9]\d*", text)
    else:
        assert "VERDANT_BANK trial=0" in text
    if "-GroveTrial" in text:
        assert re.search(r"VERDANT_GROVE state=6 proposed=[1-9]\d* offered=[1-9]\d* accepted=1", text)
    for switch, variant in (("-ValleyDuff","F1"), ("-ValleyPebbles","F2")):
        if switch in text:
            assert f"VA_BOUND {variant} " in text
    if "-ArborReview" in text:
        assert text.index("ARBOR V02 READY") < text.index("VALLEY_BEGIN")
        assert "end=fallback" not in text and re.search(r"ARBOR V02 end=travel .*stock=1", text)
    frames = {}
    size = set()
    for label, data in re.findall(r"VALLEY_FRAME (\S+) ([^\r\n]+)",text):
        assert label not in frames
        info = dict(s.split("=") for s in data.split())
        fields = ("face","t","eye","yaw","pitch","fov","sun","rain","wet","clearance")
        values = tuple(float(x) for k in fields for x in info[k].split(","))
        assert len(values)==12 and all(map(math.isfinite,values)) and values[-1]>0
        frames[label] = values
        file, = (saved/"Screenshots").glob("*/Valley-"+label+".png")
        with file.open("rb") as fp:
            assert fp.read(8)==b"\x89PNG\r\n\x1a\n"
            fp.seek(16)
            size.add((int.from_bytes(fp.read(4),"big"),int.from_bytes(fp.read(4),"big")))
    assert len(size)==1
    assert list(frames)==[f"{name}-{i:03d}" for name in SCENES for i in WINDOWS]
    for name in SCENES:
        for i in WINDOWS[:6]:
            a,b=(frames[f"{name}-{j:03d}"] for j in (i,96-i))
            assert all(abs(x-y)<.01 for x,y in zip(a[2:8],b[2:8])), (name,i)
    print(log.stem, len(frames), size, "reverse pose PASS")
    trace, = (saved/"Profiling/CSV").glob("*.csv")
    with trace.open(encoding="utf-8-sig") as fp:
        rows = [r for r in csv.DictReader(fp) if (r.get("FrameTime") or "")[:1].isdigit()]
    assert len(rows)>=len(SCENES)*150
    for key in ("FrameTime","GameThreadTime","RenderThreadTime","GPUTime","GPUSceneInstanceCount"):
        if key not in rows[0]:
            print(key, "not measured")
            continue
        x = sorted(float(r[key]) for r in rows if r.get(key))
        print(key, len(x), "median/p95/p99/max", *(round(y,3) for y in
              (statistics.median(x), x[math.ceil(.95*len(x))-1],x[math.ceil(.99*len(x))-1],x[-1])))
    return size,frames,river


if __name__ == "__main__":
    if not __debug__: raise RuntimeError("Run the comparison with assertions enabled")
    assert len(sys.argv) in (2,3)
    size,base,reference = audit(sys.argv[1])
    if len(sys.argv)==3:
        other,candidate,trial = audit(sys.argv[2])
        assert reference==trial, "river changed"
        assert size==other
        for label,pose in base.items():
            assert all(abs(a-b)<.001 for a,b in zip(pose,candidate[label])), label
        print("Matched pose, lens, simulation time and weather. Check renderer and machine settings independently.")

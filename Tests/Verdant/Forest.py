"""Compare the same scripted walk with and without island-wide spruce."""
from pathlib import Path
import re
import sys

from Genesis import one, walk

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/"Tools"))
from FrameAudit import capture, summary, TIMES, GAUGES


def split(text, total, digest):
    assert f"ARBOR V02 READY control=0 total={total} digest={digest}" in text
    assert "ARBOR V02 end=fallback" not in text
    assert re.search(r"ARBOR V02 end=travel visible=1 samples=[1-9]\d* stock=1", text)
    rows = re.findall(r"ARBOR V02 split=(\d+) mesh=(\w+) instances=([1-9]\d*) poses=([0-9a-f]{8})", text)
    expected=list(enumerate_names())
    if "-ArborForestClose" in text:
        assert digest=="84a44bd3" and "-WaymarkTest" in text and "-RenderOffscreen" in text
        assert not any(flag in text for flag in ("-ArborForestCrowns","-ArborForestShort","-ArborCoveCrowns"))
        expected=[(i,name.replace("RedSpruceD_","RedSpruceF_")) for i,name in expected]
    assert [r[:2] for r in rows]==expected
    counts = [int(row[2]) for row in rows]
    selected, = re.findall(r"ARBOR V02 selected=(\d+) assemble_ms=",text)
    assert int(selected)==sum(counts[:3]) and sum(counts)==total
    assert counts=={"84a44bd3":[3227,2353,917,1169],"13780f7c":[1594,1663,639,1499]}[digest]
    print("Spire, Gale, Break and retained fir", counts)
    return rows


def enumerate_names():
    for i, name in enumerate(("RedSpruceD_Spire","RedSpruceD_Gale","RedSpruceD_Break","FirNanite")):
        yield str(i), "SM_" + name


def trace(path, trial):
    text = path.read_text(errors="replace")
    assert "LogExit: Exiting." in text and not re.search(r"Fatal error|: Error:|Ensure condition failed", text)
    fresh = "-VerdantGenesis" in text
    digest, total = ("13780f7c",5395) if fresh else ("84a44bd3",7666)
    assert f"GENESIS_ISLAND digest={digest}" in text
    assert f"GENESIS_GROVE SM_FirNanite count={total} " in text
    if fresh:
        walk(path)
        assert "soil=MI_Escarpment" in text and "VALLEY_PILOT proxies=23 herbs=872" in text
        assert text.index("ARBOR V8 READY total=28 groups=5 skipped=0") < text.index("CsvExecCommand : Shot")
        assert "ARBOR V8 end=travel visible=1 total=28" in text
        if trial:
            assert "VERDANT_PILOT_PROOF ids=2a6aa01eb9609e6a trunks=0f41108fc0a7ac08 full=b3740891b6d0247a" in text
        else:
            assert "ARBOR V02 READY" not in text
    else:
        assert "offered=296 ids=8a792f54428d106e" in text
        if not trial:
            assert "ARBOR V02 selected=46 " in text
    if trial:
        split(text,total,digest)
        assert text.index("ARBOR V02 READY") < text.index("CsvExecCommand : Shot")
    assert "GENESIS_REACH prepared=1 verify=1 mismatches=0 " in text
    saved = path.parents[1]/"Tests"/path.stem/"Saved"
    csv, = (saved/"Profiling/CSV").glob("*.csv")
    with csv.open(encoding="utf-8-sig") as stream:
        header, frames, _ = capture(stream)
    assert len(frames)==790
    # CSV appends wall-clock execution times to the frame-indexed commands.
    events = [(i,cmd) for i,r in enumerate(frames)
              for cmd in re.findall(r"CsvExecCommand : ([^#;]+)##",r[0])]
    assert len(events)==17 and len(list((saved/"Screenshots").glob("*/*.png")))==13
    for start,end in ((300,420),(461,728)):
        for name in TIMES+GAUGES:
            if name in header:
                j = header.index(name)
                print(path.stem,start,name,summary([float(r[j]) for r in frames[start:end]]))
    points = re.findall(r"FindFloor: BP_ThirdPersonCharacter.*?location ([^\r\n]+)",text)
    assert len(points)>800 and "X=4771.753 " in points[-1]
    return (digest,events,points,one(text,"GENESIS_BASIN"),one(text,"GENESIS_CHANNEL_ROCK"),
            re.findall(r"ARBOR V8 group=(.+?) build_ms=",text))


if __name__=="__main__":
    if not __debug__ or len(sys.argv)!=3:
        raise SystemExit("Supply the two walk logs with assertions enabled")
    a,b = map(Path,sys.argv[1:])
    assert trace(a,False)==trace(b,True)
    print("PASS matched floor, commands, stream, obstacle and mixed poses")

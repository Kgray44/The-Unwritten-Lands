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


def trace(path, trial, close=None):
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
        rows=split(text,total,digest)
        assert text.index("ARBOR V02 READY") < text.index("CsvExecCommand : Shot")
    assert "GENESIS_REACH prepared=1 verify=1 mismatches=0 " in text
    saved = path.parents[1]/"Tests"/path.stem/"Saved"
    csv, = (saved/"Profiling/CSV").glob("*.csv")
    with csv.open(encoding="utf-8-sig") as stream:
        header, frames, context = capture(stream)
    assert len(frames)==790
    # CSV appends wall-clock execution times to the frame-indexed commands.
    events = [(i,cmd) for i,r in enumerate(frames)
              for cmd in re.findall(r"CsvExecCommand : ([^#;]+)##",r[0])]
    assert len(events)==17 and len(list((saved/"Screenshots").glob("*/*.png")))==13
    if close is not None:
        assert trial and not fresh and ("-ArborForestClose" in text)==close
        assert all(f in text for f in ("-WaymarkTest","-RenderOffscreen","-unattended","-Deterministic","-fps=24"))
        assert not re.search(r"Failed to compile Material|default material will be used|-(?:ArborForestShort|ArborForestCrowns|ArborCoveCrowns)",text,re.I)
        assert [row[3] for row in rows]==["e395fabf","25d178ac","a41ee899","02718ba3"]
        assert "GENESIS_REACH prepared=1 verify=1 mismatches=0 vertices=80321 " in text
        assert "ids=8a792f54428d106e full=1dc77b6e7bd2fd0d" in text
        assert "digest=84a44bd3 wind=6.000,2.000 wet=0.000" in text
        sites=re.findall(r"WILDS_SITE kind=([^\r\n]+)",text)
        assert len(sites)==33
        photos=(450,487,*range(516,706,21),750)
        expected=[(i,"Shot") for i in photos]+[(461,"Input.+key W"),(512,"Input.+key V"),
                  (513,"Input.-key V"),(728,"Input.-key W")]
        assert [(i+1,cmd) for i,cmd in events]==sorted(expected)
        for i in range(len(photos)):
            image,=(saved/"Screenshots").glob(f"*/ScreenShot{i:05}.png")
            with image.open("rb") as f:
                assert f.read(24)[16:24]==bytes.fromhex("00000500000002d0")
        for label,window in (("standing",range(300,420)),("walking",range(461,728)),("close",range(580,663))):
            clean=[frames[i-1] for i in window if min(abs(i-j) for j in photos)>4]
            for name in TIMES+GAUGES:
                if name in header:
                    print(path.stem,label,name,summary([float(r[header.index(name)]) for r in clean]))
    for start,end in (() if close is not None else ((300,420),(461,728))):
        for name in TIMES+GAUGES:
            if name in header:
                j = header.index(name)
                print(path.stem,start,name,summary([float(r[j]) for r in frames[start:end]]))
    points = re.findall(r"FindFloor: BP_ThirdPersonCharacter.*?location ([^\r\n]+)",text)
    assert len(points)>800 and "X=4771.753 " in points[-1]
    if close is not None:
        assert len(points)==871
        return (digest,events,points,one(text,"GENESIS_BASIN"),one(text,"GENESIS_CHANNEL_ROCK"),sites,context)
    return (digest,events,points,one(text,"GENESIS_BASIN"),one(text,"GENESIS_CHANNEL_ROCK"),
            re.findall(r"ARBOR V8 group=(.+?) build_ms=",text))


if __name__=="__main__":
    detail = sys.argv[1:2]==["--close"]
    logs = sys.argv[2:] if detail else sys.argv[1:]
    if not __debug__ or len(logs)!=2:
        raise SystemExit("Use [--close] CONTROL_LOG TRIAL_LOG with assertions enabled")
    a,b = map(Path,logs)
    if detail:
        assert trace(a,True,False)==trace(b,True,True)
        print("PASS matched 871 floor records, 13 views, all tree poses, river, plants, wildlife and platform")
    else:
        assert trace(a,False)==trace(b,True)
        print("PASS matched floor, commands, stream, obstacle and mixed poses")

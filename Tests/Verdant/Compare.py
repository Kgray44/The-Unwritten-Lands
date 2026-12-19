"""Validate raw Windward station receipts. Never compare unmatched camera frames."""
from pathlib import Path
import math
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/"Tools"))
from FrameAudit import TIMES, GAUGES, capture, summary

SCENES = ("V01", "V02", "V03", "V04", "V05", "V01-slope", "V05-strata", "V02-path")
WINDOWS = tuple(range(0,97,8))


def scenes(text):
    extra = ("V01-ribs",) if "-RibsReview" in text else ()
    if "-ContactReview" in text:
        extra += ("V02-roots", "V05-edge")
    return SCENES + extra


def holds(rows, names=SCENES):
    # Timed from the CSV command event, independent of editor startup.
    # Each 68-tick camera settle leaves 24 ticks to stream, 40 to measure
    # and four ticks of separation before screenshot readback.
    shots = [(i,label) for i,row in enumerate(rows)
             for label in re.findall(r"Shot filename=Valley-(\S+)\.png", row[0])]
    assert [label for _,label in shots]==[f"{s}-{j:03d}" for s in names for j in WINDOWS]
    windows = {}
    for i,label in shots:
        if not label.endswith("-000"):
            continue
        assert i>=44
        segment = rows[i-44:i-4]
        assert len(segment)==40 and all("Shot " not in row[0] for row in segment)
        windows[label[:-4]]=segment
    return windows


def timings(trace, text):
    with trace.open(encoding="utf-8-sig") as fp:
        header, rows, context = capture(fp)
    end, = re.findall(r'CSVEvent "Cmd: CsvProfile Stop" \[Frame (\d+)\]', text, re.I)
    count, = re.findall(r"LogCsvProfiler: Display:\s+Frames : (\d+)", text)
    assert len(rows)==int(count)==int(end)+1 and len(rows)>=len(SCENES)*150
    quality = tuple(re.findall(r"Applying CVar settings from Section \[(\w+Quality@\w+)\]",text))
    assert quality and context["gpu"] and context["rhiname"]
    print(context,quality)
    windows = holds(rows, scenes(text))
    warm = [row for group in windows.values() for row in group]

    def measure(group, name):
        if name not in header:
            return None
        idx=header.index(name)
        values = [float(r[idx]) for r in group if len(r)>idx and r[idx]]
        assert all(math.isfinite(v) and v>=0 for v in values),name
        # UE zero-fills unavailable counters. Never infer a gain from a gap.
        return summary(values) if len(values)==len(group) and min(values)>0 else None

    report = {}
    for title,group in (("full route including screenshots",rows),("stationary pre-shot",warm)):
        print(title,len(group),"frames")
        for key in (*TIMES,*GAUGES,"GPUSceneInstanceCount"):
            result=measure(group,key)
            if not result:
                print(key,"missing or incomplete")
                continue
            print(key,"median/p95/p99/max",*(round(result[k],3) for k in ("median","p95","p99","maximum")))
    for name,group in [*windows.items(),("overall",warm)]:
        report[name]={k:measure(group,k) for k in ("GameThreadTime","RenderThreadTime","GPUTime")}
    return context,quality,report


def compare_performance(before,after):
    assert before[:2]==after[:2],"machine, driver, engine, display or quality changed"
    for scene,values in before[2].items():
        for key,a in values.items():
            b=after[2][scene][key]
            if a is None or b is None:
                print(scene,key,"no matched timing")
                continue
            delta=b["p95"]-a["p95"]
            print(scene,key,f"stationary p95 {a['p95']:.3f} -> {b['p95']:.3f} ms ({delta:+.3f})",
                  "REVIEW" if delta>1. else "")


def audit_extensions(text):
    ford, meadow = "-FordBanks" in text, "-MeadowDrifts" in text
    if not ford:
        assert "VERDANT_BANKS " not in text
    if not meadow:
        assert "VERDANT_MEADOW " not in text
    if not (ford or meadow):
        return
    assert "-GroveWalk" in text and "-GroveTrial" in text
    # Original Windward, including the authored GrassCover override. A partial
    # fallback is safe to play but cannot qualify either optional layer.
    if ford:
        banks, = re.findall(r"VERDANT_BANKS withheld=(\d+) offered=(\d+) channel=(\d+) dry_rim=(\d+)\b",text)
        assert banks==("0","21","21","168"), banks
        assert text.index("VERDANT_BANKS ")<text.index("LANDSCAPE ready")
    if meadow:
        plants, = re.findall(r"VERDANT_MEADOW withheld=(\d+) offered=(\d+)\b",text)
        assert plants==("0","59"), plants
        assert text.index("VERDANT_MEADOW ")<text.index("LANDSCAPE ready")
    expected = {
        (True, False): ("980","237","2cd7db2742090b2f","cca16c112f5ccec7"),
        (False, True): ("809","275","33949a0facb6637f","33681aa4314cda80"),
        (True, True): ("980","296","8a792f54428d106e","1dc77b6e7bd2fd0d"),
    }
    walk, = re.findall(r"VERDANT_WALK phase=5 state=6 retained=(\d+) proposed=(\d+) checked=\2 offered=\2 ids=(\w+) full=(\w+) ",text)
    assert walk==expected[ford,meadow], walk


def audit(logfile, reports=None):
    log = Path(logfile)
    saved = log.parents[1]/"Tests"/log.stem/"Saved"
    text = log.read_text(errors="replace")
    assert "GENESIS_ISLAND digest=84a44bd3" in text and "LANDSCAPE ready" in text
    assert text.index("LANDSCAPE ready") < text.index("VALLEY_BEGIN")
    assert "VALLEY PASS" in text and "Log file closed" in text
    river, = re.findall(r"VERDANT_RIVER PASS (.+?) ms=", text)
    if "server_s=" in river:
        assert 11.999 <= float(river.split("server_s=")[1]) <= 12.043, river
        assert text.index("VERDANT_RIVER PASS") < text.index("VALLEY_BEGIN")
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
    if "-ValleyLedge" in text:
        assert "-TerraTrial" in text and "VERDANT_LEDGE material=MI_Ledge" in text
        assert "VA_LEDGE plots=1 " in text
    outcrops = int("-ValleyOutcrop" in text)+int("-TerraNorth" in text)
    if outcrops:
        assert "-ValleyBedrock" in text and f"VA_OUTCROP plots={outcrops} " in text
    if "-TerraNorth" in text:
        assert re.search(r"TERRA V01-north digest=84a44bd3 scarps=5 trees=0 rocks=0 verts=4278 tris=7911 ",text)
        assert text.count("VERDANT_NORTH registered=1 ")==1
        assert text.index("VERDANT_NORTH registered=1 ")<text.index("VERDANT_SITE trees=")
    else:
        assert "TERRA V01-north" not in text
    if "-ValleyOutcrop" in text:
        assert "-ValleyBedrock" in text and "-TerraTrial" in text
        assert "VERDANT_LEDGE material=MI_Outcrop" in text
        assert re.search(r"TERRA V05 digest=84a44bd3 exclusions=7 verts=\d+ tris=8862 ",text)
    audit_extensions(text)
    if "-GroveWalk" in text:
        assert "-GroveTrial" in text and "VERDANT_GROVE" not in text
        placed, = re.findall(r"VERDANT_WALK phase=5 state=6 retained=\d+ proposed=([1-9]\d*) checked=\1 offered=\1 ids=[0-9a-f]{16} full=[0-9a-f]{16} ", text)
        assert int(placed)>24 and text.index("VERDANT_WALK")<text.index("LANDSCAPE ready")
    elif "-GroveTrial" in text:
        assert re.search(r"VERDANT_GROVE state=6 proposed=[1-9]\d* offered=[1-9]\d* accepted=1", text)
    bedrock="F4B" if "-ValleyDistance" in text else "F4"
    if bedrock=="F4B":
        assert "-ValleyBedrock" in text and "server_s=" in river
        if outcrops:
            assert re.search(r"VA_OUTCROP plots=\d+ [^\r\n]+edition=F4B\b",text)
    for switch, variant in (("-ValleyDuff","F1"), ("-ValleyPebbles","F2"), ("-ValleyBedrock",bedrock)):
        if switch in text:
            assert f"VA_BOUND {variant} " in text
    if "-ArborReview" in text:
        assert text.index("ARBOR V02 READY") < text.index("VALLEY_BEGIN")
        assert "end=fallback" not in text and re.search(r"ARBOR V02 end=travel .*stock=1", text)
    if "-ValleyForest" in text:
        from Forest import split
        assert "-ArborRoots" in text and "-ArborReview" in text and "-ArborControl" not in text
        split(text,7666,"84a44bd3")
    elif "-ArborRoots" in text:
        assert "-ArborReview" in text and "-ArborControl" not in text
        for i,(form,n) in enumerate((("Spire",17),("Gale",18),("Break",11))):
            assert f"ARBOR V02 split={i} mesh=SM_RedSpruceD_{form} instances={n} " in text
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
    if "-TerraCrest" in text:
        assert "-RibsReview" in text and re.search(r"TERRA V01-ribs digest=84a44bd3 .* tris=[1-9]\d* ",text)
    else:
        assert "TERRA V01-ribs" not in text
    assert list(frames)==[f"{name}-{i:03d}" for name in scenes(text) for i in WINDOWS]
    for name in scenes(text):
        for i in WINDOWS[:6]:
            a,b=(frames[f"{name}-{j:03d}"] for j in (i,96-i))
            assert all(abs(x-y)<.01 for x,y in zip(a[2:8],b[2:8])), (name,i)
    print(log.stem, len(frames), size, "reverse pose PASS")
    trace, = (saved/"Profiling/CSV").glob("*.csv")
    report = timings(trace, text)
    if reports is not None:
        reports.append(report)
    return size,frames,river


if __name__ == "__main__":
    if not __debug__: raise RuntimeError("Run the comparison with assertions enabled")
    assert len(sys.argv) in (2,3)
    reports=[]
    size,base,reference = audit(sys.argv[1],reports)
    if len(sys.argv)==3:
        other,candidate,trial = audit(sys.argv[2],reports)
        assert reference==trial, "river changed"
        assert size==other and list(base)==list(candidate)
        for label,pose in base.items():
            assert all(abs(a-b)<.001 for a,b in zip(pose,candidate[label])), label
        compare_performance(*reports)
        print("Matched pose, lens, simulation time, weather and recorded hardware settings. Power and thermals unverified.")

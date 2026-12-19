"""Compare real Wildwood walks without image capture or wildlife tracing."""
from pathlib import Path
import re
import sys
from Cove import book_route, wildwood_receipt, woodland_ready
from CoveDetail import capture, summary, TIMES, GAUGES


def route(choice="Wildwood"):
    menu = book_route("menu",choice).split(",1200:")[0].split(",")
    return ",".join(x for x in menu if not x.endswith(("Shot"," Frame")))


def grass_selection(data):
    choices=("DuneBent","SunBent","TillerBent")
    requested=[x for x in choices if "-Wildwood"+x in data]
    assert len(requested)<=1
    rows=re.findall(r"WILDWOOD_(DUNEBENT|SUNBENT|TILLERBENT) ([^\r\n]*)",data)
    assert rows==[(x.upper(),"selected=1 fallback=0") for x in requested],rows
    return "SM_"+(requested[0] if requested else "Marram")


def grass_receipt(data):
    """Compare actual component placements only in the diagnostic run."""
    display=grass_selection(data)
    if "-GrassProof" not in data:
        assert "WILDWOOD_GRASS tile=" not in data
        return None
    rows=re.findall(r"WILDWOOD_GRASS tile=(-?\d+,-?\d+) base=SM_Marram display="+display+
                    r" lod=0\.70 installed=1 n=([1-9]\d*) poses=([0-9a-f]{8})(?=\s|$)",data)
    assert rows and len(rows)==data.count("WILDWOOD_GRASS tile=")
    tiles={}
    for key,count,signature in rows:
        assert tiles.setdefault(key,(count,signature))==(count,signature),key
    assert len(tiles)>1
    return display,tiles


def grass_pair(control,candidate):
    # These are installed transforms, not a frame-by-frame visibility test.
    assert control and candidate and control[0]=="SM_Marram" and candidate[0] in ("SM_DuneBent","SM_SunBent","SM_TillerBent")
    assert control[1] and control[1]==candidate[1]
    return len(control[1])


def ground_receipt(data,parallel):
    """Inspect the installed sections after the creek has carved its banks."""
    assert "-GroundVerify" in data and "-ReachVerify" in data
    assert ("-CreekInteriors" in data)==parallel
    assert ("-GroundSerialFrames" in data)!=parallel
    session,=data.split("VALLEY_GENESIS recipe=8")[1:]
    assert re.findall(r"GENESIS_GROUND_FRAMES parallel=([01]) count=66049 verified=1",session)==[str(int(parallel))]
    land,=re.findall(r"digest=([0-9a-f]+) nodes=66049",session)
    corrie=land=="996ef6ce"
    nodes=65425 if corrie else 61809
    vertices,faces=(131612,261548) if corrie else (127987,254330)
    assert f"VALLEY_MESH points={vertices} faces={faces} fields=1 sampled={vertices} " in session
    assert f"GENESIS_REACH prepared=1 verify=1 mismatches=0 vertices={nodes} " in session
    assert f"WILDWOOD_FIELDS identical={vertices} channels=3" in session
    assert data.count("GENESIS_GROUND_CHECK ")==2
    hashes=re.findall(r"GENESIS_GROUND_CHECK stage=1 ground=([A-Fa-f0-9]{40}) sea=([A-Fa-f0-9]{40}) body=3",data)
    assert len(hashes)==2
    assert data.count("WILDWOOD_INTERIORS ")==int(parallel)
    if parallel:
        proof,=re.findall(r"WILDWOOD_INTERIORS cells=(\d+) used=(\d+) total=(\d+) bytes=(\d+) verify=1 mismatches=0",session)
        cells,used,total,size=map(int,proof)
        assert (cells,used,total)==((251,56475,65425) if corrie else (237,53325,61809))
        assert 0<size<=1024*1024
    return hashes


def timing_receipt(session,choice,parallel):
    """Compare measured walks with reference checks disabled.

    This returns timing evidence only. Package receipts still require full
    verification against the serial reference.
    """
    corrie=choice=="Corrie"
    ridge=choice=="Ridge"
    before=session.split('CsvExecCommand : Input.+key W"',1)[0]
    assert woodland_ready(before,ridge=ridge,corrie=corrie)
    nodes=65425 if corrie else 61809
    assert "VERDANT_ARRIVAL placed=1 fallback=0 " in before
    assert before.count("GENESIS_REACH prepared=")==before.count("GENESIS_GROUND_FRAMES ")==1
    frames,=re.findall(rf"GENESIS_GROUND_FRAMES parallel={int(parallel)} count=66049 ms=([0-9.]+)",before)
    reach,=re.findall(rf"GENESIS_REACH prepared=1 verify=0 mismatches=0 vertices={nodes} bytes=\d+ walk_ms=([0-9.]+)",before)
    cost,=re.findall(r"GENESIS_GROUND_COST stage=1 [^\r\n]+ scope_ms=([0-9.]+)",before)
    assert before.count("WILDWOOD_INTERIORS ")==int(parallel)
    if parallel:
        cells,used=(251,56475) if corrie else (237,53325)
        assert re.search(rf"WILDWOOD_INTERIORS cells={cells} used={used} total={nodes} bytes=\d+ verify=0 mismatches=0",before)
    print("Timed frames, reach, ground ms",frames,reach,cost)
    forest,=re.findall(r"WILDWOOD_FOREST digest=\w+ trees=(\d+) bodies=(\d+) outside=(\d+) groups=(\d+) ids=(\w+)",before)
    roots,=re.findall(r"WILDWOOD_FLOOR roots=(\d+) outside=(\d+) trunks=(\d+) lupines=(\d+) ",before)
    return forest,roots


def run(log,*,diagnostic=False,ground=False,timed=None):
    data=log.read_text(errors="replace")
    assert "LogExit: Exiting." in data and "WILDWOOD_FLOOR roots=" in data
    assert not re.search(r"REGION_REJECT|Fatal error|: Error:|Ensure condition|Failed to compile Material|-WildTravel",data)
    events=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',data)
    digest,=re.findall(r"WILDWOOD_FOREST digest=([0-9a-f]+) ",data)
    choice={"cdc194a5":"Ridge","996ef6ce":"Corrie","845b1ddb":"Wildwood"}[digest]
    assert ",".join(f"{i}:{cmd}" for cmd,i in events)==route("Wildwood" if "-WildwoodRidge" in data else choice),events
    session,=data.split("VALLEY_GENESIS recipe=8")[1:]
    ridge = "-WildwoodRidge" in data or "WILDWOOD_FOREST digest=cdc194a5 " in data
    corrie=choice=="Corrie"
    if timed is not None:
        assert "-GroundAudit" in data
        assert not any(flag in data for flag in ("-ReachVerify","-GroundVerify","-GrassProof","-CheckCatchment"))
        assert ("-GroundSerialFrames" in data)!=timed and ("-CreekInteriors" in data)==timed
        proof=timing_receipt(session,choice,timed)
    else:
        proof=wildwood_receipt(session, ridge=ridge,corrie=corrie, cover=True, vale="-WildwoodHerbControl" not in data,
                          litter="WILDWOOD_LITTER building=" in data)
    if ridge:
        assert proof and proof[0][:2]==("1446","1366") and proof[0][-1]=="128116e085d8e493"
        assert proof[1][2]=="1366"
    elif corrie:
        assert proof and proof[0]==("1008","932","834","13","b87cdc07da1d1bcb")
        assert proof[1][:4]==("14988","14215","932","614")
    else:
        assert proof and proof[0]==("1608","1541","1566","13","6911f098e9386a2b")
        assert proof[1][:4]==("17122","16339","1541","665")
    assert "WILDWOOD_TRAVEL requested=1" in data
    start=session.index('CsvExecCommand : Input.+key W"')
    end=session.index('CsvExecCommand : Input.-key D"')
    assert session.index("LANDSCAPE ready trees="+proof[0][1])<start
    if ridge:
        assert all(session.index(tag)<start for tag in ("WILDWOOD_COPSE proposed=", "WILDWOOD_LITTER bound=1"))
    elif "WILDWOOD_DISPLAY generation=" in data and "-WildwoodCompare" not in data:
        assert woodland_ready(session[:start],corrie=corrie)
    if "-WildwoodRegrowth" in data:
        assert session.index("WILDWOOD_REGROWTH proposed=")<start
    if "-WildwoodLitter" in data:
        assert session.index("WILDWOOD_LITTER bound=1")<start
    floor=re.findall(r"FindFloor: BP_ThirdPersonCharacter.*?location ([^\r\n]+)",session[start:end])
    assert len(floor)>=300 and "X=4771.753" in floor[-1], floor[-1:]
    save=log.parents[1]/"Tests"/("BookRoute-"+log.stem)/"Saved"
    assert not list((save/"Screenshots").rglob("*.png"))
    csv,=(save/"Profiling/CSV").glob("*.csv")
    with csv.open(encoding="utf-8-sig") as stream:
        header,frames,meta=capture(stream)
    stamps=[i for i,r in enumerate(frames,1) if "CsvExecCommand :" in r[0]]
    assert stamps==[int(i) for cmd,i in events],stamps
    assert len(frames)>=1150
    print(log.stem, re.findall(r"WILDWOOD_(?:RESIDENCY|TRAVEL) [^\r\n]+",data))
    grass=grass_receipt(data)
    assert bool(grass)==diagnostic, "Use --grass-pair for diagnostic logs only"
    if diagnostic:
        return meta,floor,proof,grass
    if ground:
        return meta,floor,proof
    arrival=[float(r[header.index("FrameTime")]) for r in frames[289:819]]
    print("Entry 290..819 peak ms",max(arrival),"at",290+arrival.index(max(arrival)),
          "over 50 ms",sum(ms>50 for ms in arrival))
    for label,lo,hi in [("move",831,1098),("after V",890,1098),("standing",700,820)]:
        rows=frames[lo-1:hi-1]
        table={k:summary([float(r[header.index(k)]) for r in rows])
               for k in TIMES+GAUGES+("CPUUsage_Idle","GameThread/EventWait") if k in header}
        misses=[lo+i for i,r in enumerate(rows) if float(r[header.index("FrameTime")])>1000/60]
        print(label,hi-lo,"p95", {k:round(v["p95"],3) for k,v in table.items()},
              "frame p99",table["FrameTime"]["p99"],"misses",len(misses),misses[:12])
    return meta,floor,proof


if __name__=="__main__":
    if sys.argv[1]=="--route":
        print(route(sys.argv[2]) if len(sys.argv)>2 else route())
    elif sys.argv[1]=="--timing-pair":
        assert len(sys.argv)==4
        control=run(Path(sys.argv[2]),timed=False)
        assert control==run(Path(sys.argv[3]),timed=True)
        print("PASS timing pair",len(control[1]),"floor samples")
    elif sys.argv[1]=="--ground-pair":
        assert len(sys.argv)==4
        left,right=map(Path,sys.argv[2:])
        a=ground_receipt(left.read_text(errors="replace"),False)
        b=ground_receipt(right.read_text(errors="replace"),True)
        assert a==b,(a,b)
        control=run(left,ground=True)
        assert control==run(right,ground=True)
        print("PASS ground, sea, reach projections and",len(control[1]),"floor samples",a[-1])
    elif sys.argv[1]=="--grass-pair":
        assert len(sys.argv)==4
        control=run(Path(sys.argv[2]),diagnostic=True)
        candidate=run(Path(sys.argv[3]),diagnostic=True)
        assert control[:3]==candidate[:3]
        count=grass_pair(control[3],candidate[3])
        print("PASS",count,"distinct tiles and",len(control[1]),"floor samples")
    else:
        baseline=run(Path(sys.argv[1]))
        for other in sys.argv[2:]:
            assert baseline==run(Path(other))
        print("PASS",len(baseline[1]),"floor samples")

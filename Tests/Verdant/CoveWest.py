"""Compare extra mixed woodland behind the opening. Walk in both directions."""
import re
import sys
from pathlib import Path
from Cove import ROUTES
from CoveDetail import capture, summary, TIMES, GAUGES

SHOTS = (810,865,909,934,961,989,1015,1043,1075,1125,1160,1190,1217,1247,1273,1310)
def route():
    commands = {764:"Genesis.BookRoute West",820:"Input.+key V",821:"Input.-key V",
                875:"Genesis.BookRoute Southwest",920:"Input.+key W",1050:"Input.-key W",
                1090:"Genesis.BookRoute Northeast",1140:"Input.+key W",1270:"Input.-key W"}
    for n in SHOTS:
        commands[n-1]="Genesis.BookRoute Observe"
        commands[n]="Shot"
    return ROUTES["menu"].split("820:Shot")[0]+",".join(f"{i}:{commands[i]}" for i in sorted(commands))


def read(log,active):
    data=log.read_text(errors="replace")
    assert "LogExit: Exiting." in data and "-VerdantGenesis" not in data
    assert not re.search(r": Error:|Fatal error|Ensure condition|end=fallback|Failed to compile Material",data)
    assert set(re.findall(r"-CoveWest(\w*)\b",data))==({""} if active else {"Control"})
    events=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',data)
    assert ",".join(f"{i}:{k}" for k,i in events)==route()
    s=data.split("VALLEY_GENESIS recipe=8")[1]
    ready=s.split("CsvExecCommand : Shot")[0]
    for check in ("VALLEY_READY recipe=8 available=1 producer=54530103 digest=13780f7c",
                  "GENESIS_REACH prepared=1 verify=1 mismatches=0 vertices=63505 ",
                  "VERDANT_ARRIVAL placed=1 fallback=0 ","VALLEY_PILOT proxies=23 herbs=872 ",
                  "ARBOR V02 selected=3896 ", "ARBOR V02 READY control=0 total=5395 ",
                  "ARBOR V8 READY total=28 groups=5 skipped=0 digest=13780f7c",
                  "VERDANT_PILOT_PROOF ids=2a6aa01eb9609e6a trunks=0f41108fc0a7ac08 full=b3740891b6d0247a"):
        assert ready.count(check)==1,check
    if active:
        for check in ("VERDANT_WEST ready=1","tiles=64 trees=17 physical=15 herbs=605 groups=4",
                      "VERDANT_WEST_PROOF ids=6b8a90af0e069305 trunks=74d7b3b70f98e90d full=eb20d869cb5c3874",
                      "VALLEY_WEST proxies=15 herbs=605","ARBOR V8_EXT READY total=17 groups=4 skipped=0"):
            assert ready.count(check)==1,check
        assert re.findall(r"ARBOR V8_EXT group=(\d+).*? count=(\d+)",ready)==[
            ("101","5"),("202","5"),("301","2"),("302","5")]
        assert "ARBOR V8_EXT end=travel visible=1 total=17" in s
    else:
        assert all(k not in s for k in ("VERDANT_WEST ","VALLEY_WEST ","ARBOR V8_EXT"))
    views=re.findall(r"COVE_WEST_VIEW pawn=([^\r\n]+)",s)
    assert len(views)==len(SHOTS)
    xyz=[tuple(map(float,r.split()[0].split(","))) for r in views]
    assert xyz[8][0]<-1000 and xyz[8][1]<-1100 and abs(xyz[-1][0])<200 and abs(xyz[-1][1])<200,xyz
    saved=log.parents[1]/"Tests"/("BookRoute-"+log.stem)/"Saved"
    csv,=(saved/"Profiling/CSV").glob("*.csv")
    assert len(list((saved/"Screenshots").glob("*/*.png")))==len(SHOTS)+3
    with csv.open(encoding="utf-8-sig") as stream:
        header,frames,info=capture(stream)
    assert len(frames)>=1320
    walking=[frames[i-1] for i in (*range(920,1050),*range(1140,1270)) if min(abs(i-j) for j in SHOTS)>4]
    print(log.stem,xyz[8],xyz[-1])
    for field in TIMES+GAUGES:
        if field in header:
            print(field,summary([float(r[header.index(field)]) for r in walking]))
    return views,info,re.findall(r"(?:ARBOR V8 group=.*?poses=\w+|ARBOR V02 split=.*?poses=\w+|GENESIS_BASIN [^\r\n]+|WILDS_SITE [^\r\n]+)",s)


if __name__=="__main__":
    if sys.argv[1:]==["--route"]:
        print(route())
    else:
        assert __debug__ and len(sys.argv)==3
        a,b=map(Path,sys.argv[1:])
        assert read(a,False)==read(b,True)
        print("PASS matched poses, opening trees, wildlife, basin and platform")

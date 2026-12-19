"""Print one guarded Core BookRoute sequence, or inspect its 24 Hz audit log.

Requires Core's ordinary mixed Wildwood offscreen menu invocation with
-VerdantRoam -WoodlandSample -ZephyrAudit. Upstream also requires
-WildwoodReachReview. Add -ZephyrSight for the optional --sight check
of reference-frame geometry. No engine launch or file writes.
"""
import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from Cove import book_route

SITES = {"V11": "Margin", "V12": "Stand", "V13": "Reach",
         "Bank": "TurnBank", "Upstream": "Boil", "Walker": "Watch",
         "Maple": "MapleBase", "TrailRain": "Watch",
         "Spruce": "SpruceBase", "Birch": "BirchBase", "Sprint": "Watch"}
ROOTS = {"Spruce": 1, "Maple": 2, "Birch": 3}
SHOWERS = {"V12", "Maple", "TrailRain"}
PLAYER = {"Walker", "TrailRain", "Sprint"}
BEGIN, END = 1192, 2632
STORM, CLEAR = 1216, 1504


def route(view):
    intro = book_route("menu", "Wildwood").split("1120:Shot,", 1)[0]
    assert intro.endswith("1098:Input.-key W,")
    events = {1120: SITES[view], BEGIN: "ReadEye", END: "ReadEye", 2660: "Resume"}
    if view in SHOWERS:
        events.update({STORM: "ZephyrStorm", CLEAR: "ZephyrClear"})
    commands = {frame: "Genesis.BookRoute "+name for frame, name in events.items()}
    for frame in (1200, 1464, 1590, 1614, 1638, 1662, 1686, 1710, 1812, 1980, 2220, 2620):
        commands[frame] = "Shot"
    if view=="Sprint":
        commands.update({1770:"Input.+key LeftShift",1772:"Input.+key W",
                         1796:"Shot",1802:"Shot",1808:"Shot",1816:"Input.-key W",
                         1818:"Input.-key LeftShift",1820:"Shot",1826:"Shot"})
    return intro + ",".join(f"{i}:{commands[i]}" for i in sorted(commands))


def inspect(view, path, require_sight=False):
    if not __debug__:
        raise RuntimeError("Run with Python assertions enabled")
    data = path.read_text(errors="replace")
    assert "LogExit: Exiting." in data and "REGION_REJECT" not in data
    assert "WOODLAND_DRIFT cadence=frame" in data
    commands=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',data)
    assert ",".join(f"{frame}:{name}" for name,frame in commands)==route(view)
    assert re.search(r"WOODLAND_SEATS total=[1-9]\d* missing=0\b", data)
    if view=="Upstream":
        assert "REGION_WATER site=Boil " in data
    elif view in ROOTS:
        assert f"REGION_ROOT family={ROOTS[view]} " in data
    elif view not in PLAYER:
        assert f"REGION_SAMPLE site={SITES[view]} " in data
    eyes = list(re.finditer(r"REGION_EYE digest=845b1ddb detached=(\d) xyz=([-.,\d]+) direction=([-.,\d]+) fov=([\d.]+)",data))
    assert len(eyes)==2 and all(int(e[1])==int(view not in PLAYER) for e in eyes)
    if view=="Sprint":
        assert "-ZephyrPlant" in data
        assert eyes[0][2]!=eyes[1][2]
    elif view in PLAYER:
        # Permit small breathing offsets on the live player camera.
        for i,limit in ((2,12.), (3,2.), (4,1.)):
            a,b=([float(x) for x in e[i].split(",")] for e in eyes)
            assert len(a)==len(b) and max(abs(x-y) for x,y in zip(a,b))<=limit
    else:
        assert eyes[0].groups()==eyes[1].groups()
    segment=data[eyes[0].end():eyes[1].start()]
    if view in SHOWERS:
        assert re.findall(r"GENESIS_SHOWER start=[.\d]+ target=([.\d]+)",segment)==["1.000","0.000"]
    rows=re.findall(r"WOODLAND_DRIFT parents=(\d+) emitted=(\d+) contacts=(\d+) alive=(\d+) resting=(\d+) floating=(\d+) visible=(\d+) triangles=(\d+) ms=[.\d]+ air=(\w+) water=(\w+) rest=(\w+)",segment)
    assert abs(len(rows)-(END-BEGIN))<=1
    for r in rows:
        reads,births,hits,live,rest,water,visible,tris=map(int,r[:8])
        assert reads<=432 and births<=2 and hits<=25 and rest+water<=live<=24
        assert visible<=live and tris==(384 if visible else 0)
    print(view,eyes[0].groups(),"updates",len(rows),"births",sum(int(r[1]) for r in rows))
    for idx,kind in enumerate(("maple","birch","needle","samara","twig","drop","tuft","pollen","dust","grit","gnat","bee")):
        print(kind,"air submissions",sum(bool(int(r[8],16)&(1<<idx)) for r in rows))
    print("floating submissions",sum(bool(int(r[9],16)) for r in rows))
    events=re.findall(r"ZEPHYR_EVENT t=[.\d]+ rain=([.\d]+) drip=(\d+) impact=(\d+) settle=(\d+) lift=(\d+) enter=(\d+)",segment)
    print("events", {key:sum(int(r[i]) for r in events) for i,key in
                    enumerate(("drip","impact","settle","gust lift","water entry"),1)})
    if view=="Sprint":
        plants=re.findall(r"ZEPHYR_PLANT speed=([.\d]+) leaves=(\d+) scatter=(\d+)",segment)
        assert plants and all(float(speed)>=460. and int(loose)<=2 and int(insects)<=3
                              for speed,loose,insects in plants)
        loose=sum(int(p[1]) for p in plants)
        insects=sum(int(p[2]) for p in plants)
        litter=segment.count("ZEPHYR_LITTER lift=1")
        print("sprint contacts",len(plants),"loose",loose,"ground litter",litter,"insects",insects)
        assert loose+insects+litter, "No eligible material disturbed on this sprint"
    sight=re.findall(r"ZEPHYR_SIGHT air=(\w+) water=(\w+) rest=(\w+)",segment)
    if require_sight or sight:
        assert len(sight)==len(rows)
        for frame,r in zip(sight,rows):
            assert all(int(mask,16)&~int(r[j+8],16)==0 for j,mask in enumerate(frame))
        if view in SHOWERS:
            offset,column,wanted=CLEAR-BEGIN+96,0,1<<5
        elif view in ("V13","Bank","Upstream"):
            offset,column,wanted=0,1,31
        elif view in ("Spruce","Birch"):
            offset,column,wanted=0,0,4 if view=="Spruce" else 2
        elif view=="Sprint":
            offset,column,wanted=1772-BEGIN,0,15|(1<<10)|(1<<11)
        elif view=="V11":
            offset,column,wanted=0,0,(1<<6)|(1<<7)|(1<<10)|(1<<11)
        else:
            offset,column,wanted=0,0,15
        candidates=[BEGIN+i for i,frame in enumerate(sight) if i>=offset and int(frame[column],16)&wanted]
        shots=[int(frame) for name,frame in commands if name=="Shot" and any(abs(int(frame)-i)<=1 for i in candidates)]
        print("reference projection frames",len(candidates),"first",candidates[:3],"shots within one update",shots)
        if require_sight:
            assert candidates, "No matching projection into the 1920x1080 reference frame"
    if view in SHOWERS:
        # Start four seconds after the clearing request, beyond the 3 s ramp.
        after=rows[CLEAR-BEGIN+96:]
        drops=sum(bool(int(r[8],16)&(1<<5)) for r in after)
        print("post-clear submissions",drops)
        cleared=re.split(r"GENESIS_SHOWER start=[.\d]+ target=0.000",segment)[-1]
        assert drops and re.search(r"ZEPHYR_EVENT t=[.\d]+ rain=0.000 drip=1\b",cleared)
    elif view in ("V13","Bank","Upstream"):
        assert any(int(r[9],16) for r in rows)
    elif view in ("Spruce","Birch"):
        mask=4 if view=="Spruce" else 2
        assert any(int(r[8],16)&mask for r in rows)
    elif view=="V11":
        assert any(int(r[8],16)&((1<<6)|(1<<7)|(1<<10)|(1<<11)) for r in rows)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("view",choices=SITES)
    parser.add_argument("--log",type=Path)
    parser.add_argument("--sight",action="store_true")
    args=parser.parse_args()
    if args.log:
        inspect(args.view,args.log,args.sight)
    else:
        print(route(args.view))

"""On-foot, unbroken contact shots. Development editor only at 30 Hz.

Use -Deterministic -fps=30 -DeterministicAudio -CoastAudio -VerdantRoam -UnderbrushWalk -UnderbrushWitness in both runs.
Request -UnderbrushControl -ForestSoleControl first, then -Underbrush. No time comparison.
"""
from pathlib import Path
import math
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Verdant"))
from Cove import book_route
from BrushWitness import samples

BEARINGS = {"Wildwood": ("845b1ddb", 40), "Corrie": ("996ef6ce", 83), "Ridge": ("cdc194a5", 139)}
FIRST = 887
FRAMES = 96
# The menu's three Frame commands also produce screenshots.
PREFIX = book_route("menu","Ridge").split("820:Shot")[0].count(":Genesis.BookRoute Frame")


def route(place, side=False):
    if place not in BEARINGS:
        raise ValueError(place)
    menu = book_route("menu", place).split("820:Shot")[0]
    orders = [
        "820:Input.+key V", "821:Input.-key V", "855:Genesis.BookRoute BrushWalk",
        "871:Genesis.BookRoute ReadEye", "874:Input.+key W",
        "886:Genesis.BookRoute ListenStart", "983:Genesis.BookRoute ListenEnd",
        "978:Input.-key W", "997:Genesis.BookRoute ReadEye", "1020:Genesis.BookRoute Ahead"]
    if side:
        assert place=="Ridge"
        orders.extend(("872:Genesis.BookRoute BrushSide","884:Genesis.BookRoute ReadEye","985:Genesis.BookRoute Resume"))
    orders.extend(f"{i}:Shot" for i in range(FIRST,FIRST+FRAMES))
    return menu + ",".join(sorted(orders, key=lambda s:int(s.split(":")[0])))


def read(root, place, suffix, active):
    name = "118-" + place + "Walk" + suffix
    data = (root/"Evidence"/(name+".log")).read_text(errors="replace")
    assert "LogExit: Exiting." in data and "WILDWOOD_DISPLAY generation=8" in data
    assert not re.search(r"Fatal error|: Error:|Ensure condition|REGION_REJECT", data)
    assert re.search(r"(?i)Command Line: .*?-fps=30\b",data)
    events = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', data)
    assert data.count("CsvExecCommand : Genesis.BookRoute Frame")==PREFIX
    side = any(cmd=="Genesis.BookRoute BrushSide" for cmd,_ in events)
    assert ",".join(f"{n}:{cmd}" for cmd,n in events) == route(place,side)
    digest, bearing = BEARINGS[place]
    eyes = re.findall(r"REGION_EYE digest=(\w+) detached=0 xyz=([-\d.,]+) direction=([-.\d]+),([-.\d]+) fov=([\d.]+)", data)
    assert len(eyes) == 2 and all(d==digest and abs(float(yaw)-bearing)<1 and
                                 abs(float(pitch)+51)<2 for d,_,pitch,yaw,_ in eyes)
    start, end = (list(map(float, eye[1].split(","))) for eye in eyes)
    forward = ((end[0]-start[0])*math.cos(math.radians(bearing))+
               (end[1]-start[1])*math.sin(math.radians(bearing)))/100
    print(name, "travel m", round(forward,2))
    assert forward > 5
    assert "WILDWOOD_LITTER bound=1" in data and "WOODLAND_CANOPY complete=1" in data
    ids = re.findall(r"WILDWOOD_(?:BELT version=2|REGROWTH|COPSE|EXTRA layer=Juvenile|DRIFTS|BRAKES) .+?ids=(\w+)",data)
    assert len(ids)==6
    if active:
        assert f"UNDERBRUSH selected=1 digest={digest}" in data
        assert re.findall(r"UNDERBRUSH grid=1 snapshot=(\w+)",data) == re.findall(
            r"WILDWOOD_LITTER building=1 digest=\w+ snapshot=(\w+)",data) != []
    else:
        assert "UNDERBRUSH selected=" not in data and "UNDERBRUSH grid=" not in data
    motion = data.split("CsvExecCommand : Input.+key W")[1].split("CsvExecCommand : Input.-key W")[0]
    steps = re.findall(r"FindFloor: BP_ThirdPersonCharacter.*?location ([^\r\n]+)",motion)
    rows = list(samples(motion.splitlines(),active))
    print("contacts",len(rows),sorted({r["mesh"] for r in rows}),"floor samples",len(steps))
    assert len(steps)>=90 and rows
    assert not active or any(float(row["grid"]) > 0 for row in rows)
    folder = root/"Tests"/("BookRoute-"+name)/"Saved/Screenshots/WindowsEditor"
    assert sorted(folder.glob("ScreenShot*.png"))==[folder/f"ScreenShot{i:05d}.png" for i in range(PREFIX+FRAMES)]
    cameras = re.findall(r"REGION_EYE digest=\w+ detached=1 xyz=(.+)",data)
    assert len(cameras)==int(side)
    return ids, eyes, steps, cameras


if __name__ == "__main__":
    if sys.argv[1] in ("--route","--side"):
        print(route(sys.argv[2],sys.argv[1]=="--side"))
    else:
        root, place, a, b = sys.argv[1:]
        assert read(Path(root),place,a,False)==read(Path(root),place,b,True)
        print("PASS matched cohorts, path and cameras")

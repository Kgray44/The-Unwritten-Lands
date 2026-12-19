"""Matched oblique and overhead checks. Independent camera sites do not test pawn traversal."""
from pathlib import Path
import re
import sys
from Cove import BOOK, book_route, wildwood_receipt

PLAYER = ("Across", "Underfoot")
REMOTE = ("Grove", "Margin", "Crag", "Summit", "Shore", "Pool", "Bank", "Mouth", "Divide")


def route(choice):
    assert choice in BOOK
    prefix = book_route("menu", choice).split("1120:Shot,")[0].rstrip(",")
    commands = [prefix]
    for i, name in enumerate(PLAYER + REMOTE + ("Resume",)):
        frame = 1120 + 88*i
        commands.extend((f"{frame}:Genesis.BookRoute {name}", f"{frame+62}:Genesis.BookRoute ReadEye",
                         f"{frame+63}:Shot", f"{frame+77}:Shot"))
    return ",".join(commands)


def audit(log):
    data = log.read_text(errors="replace")
    assert "-VerdantRoam" in data and "LogExit: Exiting." in data
    assert not re.search(r"REGION_REJECT|Fatal error|: Error:|Ensure condition|Failed to compile Material", data)
    move = re.findall(r"REGION_SITE name=(\w+) digest=(\w+) xyz=([-,.\d]+)", data)
    eyes = re.findall(r"REGION_EYE digest=(\w+) detached=(\d) xyz=([-,.\d]+) direction=([-,.\d]+)", data)
    assert tuple(row[0] for row in move)==REMOTE, move
    assert [row[1] for row in eyes] == ["0"]*len(PLAYER)+["1"]*len(REMOTE)+["0"], eyes
    assert len({row[0] for row in eyes})==1
    assert re.findall(r"VALLEY_GENESIS recipe=8 digest=(\w+)", data)==[eyes[0][0]]
    keys = re.findall(r"GENESIS_BOOK key=(\w+) handled=1",data)
    assert keys[:3]==["Down","Down","Enter"] and keys[-2:]==["Enter","Enter"]
    if keys[3:-2]==["Down"]*7:
        assert eyes[0][0]=="845b1ddb"
        proof=wildwood_receipt(data.split("VALLEY_GENESIS recipe=8")[1],
            cover="-WildwoodFloorControl" not in data,vale="-WildwoodHerbControl" not in data)
        assert proof and proof[0]==("1608","1541","1566","13","6911f098e9386a2b")
        assert proof[1][:4]==("17122","16339","1541","665")
    for e, desired in zip(eyes, ((12.,90.),(-72.,12.))):
        assert all(abs((angle-target+180.)%360.-180.)<1.
                   for angle,target in zip(map(float,e[3].split(",")),desired)),e
    for pose, view in zip(move, eyes[len(PLAYER):]):
        assert pose[1:]==(view[0],view[2]), (pose,view)
    directory = log.parents[1]/"Tests"/("BookRoute-"+log.stem)/"Saved"/"Screenshots"/"WindowsEditor"
    pictures = sorted(directory.glob("ScreenShot*.png"))
    assert len(pictures)==15+len(eyes)*2, len(pictures)
    return eyes


if __name__=="__main__":
    if sys.argv[1]=="--book":
        print(route(sys.argv[2]))
    else:
        first = audit(Path(sys.argv[1]))
        for path in sys.argv[2:]:
            assert first==audit(Path(path))
        print("PASS",first[0][0],len(first),"camera holds")

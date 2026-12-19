"""Matched oblique and overhead checks. Independent camera sites do not test pawn traversal."""
from pathlib import Path
import re
import sys
from Cove import BOOK, book_route, wildwood_receipt

PLAYER = ("Across", "Underfoot")
REMOTE = ("Grove", "Margin", "Crag", "Summit", "Shore", "Pool", "Bank", "Mouth", "Divide")


def route(choice, study=False):
    assert choice in BOOK
    prefix = book_route("menu", choice).split("1120:Shot,")[0].rstrip(",")
    if study:
        assert choice=="Wildwood" and prefix.count("820:Shot,")==1
        prefix = prefix[prefix.index("820:Shot,"):]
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
    if "-WildwoodWater" in data:
        (samples,points),=re.findall(r"WILDWOOD_RIVER film=M_Freshwater sampled=(\d+) points=(\d+)",data)
        assert int(samples)>0 and samples==points
    if "-WildwoodLitter" in data:
        assert "WILDWOOD_LITTER fallback" not in data and "WILDWOOD_LITTER bound=1" in data
        assert "material=MI_Litter " in data and "soil=MI_Litter" in data
        assert data.index("WILDWOOD_LITTER bound=1")<data.index('CsvExecCommand : Shot" [Frame 820]')
    if "-WildwoodRegrowth" in data:
        assert "WILDWOOD_REGROWTH fallback" not in data and data.count("WILDWOOD_REGROWTH proposed=")==1
        assert data.index("WILDWOOD_REGROWTH proposed=")<data.index('CsvExecCommand : Shot" [Frame 820]')
    if "-WildwoodScarps" in data:
        assert "WILDWOOD_SCARPS fallback" not in data
        (n, kept, skipped, groups), = re.findall(r"WILDWOOD_SCARPS accepted=(\d+) visible=(\d+) omitted=(\d+) groups=(\d+)",data)
        assert int(n)==int(kept)+int(skipped) and int(kept)>0 and int(groups)==3
    for flag, prefix, total in (("Leader","RedSpruceLeader",3),("Folia","Folia",8)):
        if "-Wildwood"+flag in data:
            assert len(set(re.findall("WILDWOOD_FORM code=[0-9]+ mesh=SM_"+prefix+r"_(\w+)",data)))==total
    study = "-WildwoodStudy" in data
    if study:
        assert not keys and "-VerdantGenesis" in data and "-ValleySeed=204" in data
        assert "VALLEY_RETURN action=saved" not in data
        signature="9d70615f" if "-WildwoodTill" in data else "e5254341" if "-WildwoodSpurs" in data else "845b1ddb"
        assert eyes[0][0]==signature
        assert "GENESIS_REACH prepared=1 verify=1 mismatches=0 " in data
        assert "GENESIS_DISCHARGE rate_m3_s=0.50555 sections=675 " in data
        assert "WILDWOOD_FOREST digest="+signature in data and "WILDWOOD_FLOOR roots=" in data
        assert "LANDSCAPE ready trees=" in data and "WILDWOOD_COVER sampled=127987 points=127987" in data
        assert "VALLEY_PILOT" not in data and "LANDSCAPE stock fallback" not in data
    else:
        assert keys[:3]==["Down","Down","Enter"] and keys[-2:]==["Enter","Enter"]
    if keys[3:-2]==["Down"]*7:
        assert eyes[0][0]=="845b1ddb"
        proof=wildwood_receipt(data.split("VALLEY_GENESIS recipe=8")[1],
            cover="-WildwoodFloorControl" not in data,vale="-WildwoodHerbControl" not in data,
            litter="-WildwoodLitter" in data)
        assert proof and proof[0]==("1608","1541","1566","13","6911f098e9386a2b")
        assert proof[1][:4]==("17122","16339","1541","665")
    for e, desired in zip(eyes, ((12.,90.),(-72.,12.))):
        assert all(abs((angle-target+180.)%360.-180.)<1.
                   for angle,target in zip(map(float,e[3].split(",")),desired)),e
    for pose, view in zip(move, eyes[len(PLAYER):]):
        assert pose[1:]==(view[0],view[2]), (pose,view)
    directory = log.parents[1]/"Tests"/("BookRoute-"+log.stem)/"Saved"/"Screenshots"/"WindowsEditor"
    pictures = sorted(directory.glob("ScreenShot*.png"))
    assert len(pictures)==(12 if study else 15)+len(eyes)*2, len(pictures)
    return eyes


if __name__=="__main__":
    if sys.argv[1] in ("--book","--study"):
        print(route(sys.argv[2],sys.argv[1]=="--study"))
    else:
        first = audit(Path(sys.argv[1]))
        for path in sys.argv[2:]:
            assert first==audit(Path(path))
        print("PASS",first[0][0],len(first),"camera holds")

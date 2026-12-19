"""Paired river and slope photographs. These are detached eyes, not walking tests."""
from pathlib import Path
import math
import re
import sys

from Cove import book_route
from Package import bank_ready
from Roam import scrambled

VALLEYS = {"845b1ddb": "Wildwood", "996ef6ce": "Corrie", "cdc194a5": "Ridge"}
VIEWS = ("TurnBank", "BankUp", "BankDown", "ForestBank", "Reach", "Slope", "Crag", "Summit")


def route(choice):
    assert choice in VALLEYS.values()
    commands = [book_route("menu", choice).split("1120:Shot,")[0].rstrip(",")]
    for i, view in enumerate(VIEWS + ("Resume",)):
        t = 1120 + 88*i
        commands.extend((f"{t}:Genesis.BookRoute {view}", f"{t+62}:Genesis.BookRoute ReadEye", f"{t+63}:Shot"))
    return ",".join(commands)


def verify(data, planted):
    assert "LogExit: Exiting" in data and "-WoodlandSample" in data
    assert not re.search(r"REGION_REJECT|Ensure condition failed|Fatal error|: Error:", data)
    assert ("-WoodlandRiparianControl " in data) == (not planted)
    assert planted or "-WoodlandRiparian " not in data
    sites = re.findall(r"REGION_SITE name=(\w+) digest=(\w+) xyz=([-,.\d]+) target=([-,.\d]+)", data)
    assert tuple(row[0] for row in sites) == VIEWS
    digest = sites[0][1]
    commands = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', data)
    assert ",".join(f"{n}:{cmd}" for cmd,n in commands) == route(VALLEYS[digest])
    eyes = re.findall(r"REGION_EYE digest=(\w+) detached=1 xyz=([-,.\d]+) direction=([-,.\d]+) fov=83\.000", data)
    assert len(eyes) == len(sites)
    for (_, key, xyz, _), (actual, eye, _) in zip(sites, eyes):
        assert digest == key == actual and eye == xyz
    assert len({s[2] for s in sites[:3]}) == 1
    (p, a), (q, b) = (tuple(map(float, e[2].split(","))) for e in eyes[1:3])
    assert abs(p + math.degrees(math.atan2(140,1800))) < .01 and abs(p-q) < .01
    assert abs(abs(a-b) - 180.) < .01
    reaches = re.findall(r"REGION_SAMPLE site=(\w+) index=(\d+) rank=(\w+) reach=(\d+) depth_m=([.\d]+)", data)
    assert tuple(r[0] for r in reaches) == VIEWS[:5]
    assert len({r[1:4] for r in reaches[:4]}) == 1
    for _, i, rank, _, depth in reaches:
        assert int(rank,16) == scrambled(int(digest,16)^int(i)^0x3ed1102b) and float(depth) >= .04
    ready = "WOODLAND_BANK complete=1 "
    assert data.count(ready) == int(planted)
    if planted:
        assert bank_ready(data,VALLEYS[digest])
        assert data.index(ready) < data.index("REGION_SITE name=TurnBank")
        complete = data.split(ready)[1].splitlines()[0]
        values = dict(re.findall(r"(\w+)=([\w.]+)", complete))
        count = int(values["alder"]) + int(values["willow"])
        assert count == int(values["left"]) + int(values["right"]) == data.count("WOODLAND_BANK_SITE ")
        assert min(int(values[s]) for s in ("left", "right")) > 0
        print(VALLEYS[digest], complete)
    return sites, eyes, reaches


def shoulders(control, trial):
    """Hold both banks and cameras fixed while checking the added dry ground cover."""
    assert verify(control, True) == verify(trial, True)
    assert "-WoodlandBanks " in trial and "-WoodlandBanks " not in control
    sites = r"WOODLAND_BANK_SITE [^\r\n]+"
    assert re.findall(sites, control) == re.findall(sites, trial)
    def patches(data):
        found = re.findall(r"WILDWOOD_SWARD tile=(-?\d+/-?\d+) snapshot=(\w+) sampled=(\d+) kept=(\d+)", data)
        rows = {tile:(snapshot, int(n), int(kept)) for tile,snapshot,n,kept in found}
        assert rows and len(rows)==len(found)
        return rows
    before, after = patches(control), patches(trial)
    assert before.keys()==after.keys()
    added = re.findall(r"WOODLAND_BANKS tile=(-?\d+/-?\d+) snapshot=(\w+) base=(\d+) offers=(\d+) held=(\d+) shoulder=(\d+) slope=(\d+)", trial)
    assert added and "WOODLAND_BANKS tile=" not in control
    seen = set()
    banks = hills = 0
    for tile,snapshot,base,offers,held,x,y in added:
        assert tile not in seen
        seen.add(tile)
        base,offers,held,x,y=map(int,(base,offers,held,x,y))
        assert held+x+y<=offers
        if tile not in before:
            assert base==offers==0
            continue
        assert before[tile]==(snapshot, after[tile][1], base)
        assert after[tile]==(snapshot, before[tile][1], base+x+y)
        banks+=x
        hills+=y
    assert all(before[t]==after[t] for t in before.keys()-seen)
    assert banks and hills, (banks,hills)
    print("Matched",len(before),"tiles. Additional tufts on banks",banks,"and slopes",hills)


if __name__ == "__main__":
    if len(sys.argv)==4 and sys.argv[1]=="--shoulders":
        shoulders(*(Path(f).read_text(errors="replace") for f in sys.argv[2:]))
    elif len(sys.argv)==2:
        print(route(sys.argv[1]))
    else:
        control, trial = (verify(Path(f).read_text(errors="replace"), i==1)
                          for i, f in enumerate(sys.argv[1:]))
        assert control == trial, "changed geography, channel or camera"
        print("Matched views. Inspect original frames for visual coverage.")

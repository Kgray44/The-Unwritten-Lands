"""Replay a packaged/editor walk against accepted supplemental discs only.

Outputs are omnidirectional upper counts and uniform LOD scenarios. This is
neither a rendering or timing measurement nor a proposal to spawn at view time.
"""
from collections import Counter, defaultdict
import csv
import json
import math
from pathlib import Path
import re
import sys

# Arbor A7 6428236b and A8 197d94cf. Submitted triangle budgets, no
# inference about visibility, overdraw, shadows, or the renderer's LOD.
TIERS = {
    401:(870,294,57,25), 402:(814,270,57,25), 403:(1278,296,75,25), 404:(1162,228,75,25),
    405:(396,104,40,28), 406:(1063,333,164,107), 407:(466,178,100,60), 408:(506,203,115,75),
    409:(674,260,96,30), 410:(906,444,245,103),
    411:(2181,865,342,45), 412:(2336,753,284,239), 413:(3053,745,487,301), 414:(3239,1790,705,430),
}
vale = Path(__file__).resolve().parents[3]/"Tools/Verdant/Biosphere/Vale.json"
for n, plant in enumerate(json.loads(vale.read_text())["forms"], 501):
    TIERS[n] = tuple(plant["triangles"])

for plant in json.loads(vale.with_name("Copse.json").read_text())["forms"]:
    TIERS[plant["code"]] = tuple(plant["triangles"])


def route(log):
    locations = [[], []]
    visit = -1
    active = False
    saved = restored = switched = False
    mark = None
    # Use the input events, not the launcher's list of planned commands.
    for line in Path(log).read_text(encoding="utf-8", errors="replace").splitlines():
        if "WILDWOOD_FOREST digest=845b1ddb" in line:
            assert "ids=6911f098e9386a2b" in line
            visit += 1
        if "WILDWOOD_FLOOR roots=17122 outside=16339 trunks=1541 lupines=665" in line:
            active = True
        if 'CSVEvent "CsvExecCommand : Input.+key N"' in line:
            active = False
            switched = True
        if "GENESIS_NOTICE Waymark saved" in line:
            saved = True
            mark = locations[visit][-1]
        if 'CSVEvent "CsvExecCommand : Input.+key B"' in line:
            restored = True
        if not active or " FindFloor:" not in line:
            continue
        where = re.search(r"BP_ThirdPersonCharacter_C_0 at location X=([-\d.]+) Y=([-\d.]+)",line)
        if where:
            point = tuple(.01*float(x) for x in where.groups())
            journey = locations[visit]
            if not journey or journey[-1] != point:
                journey.append(point)
    assert visit == 1 and mark and saved and switched and restored
    assert len(locations[0])>100 and len(locations[1])>12
    assert math.dist(locations[1][0],mark)<.05
    return locations,mark


def poses(path):
    records = {}
    value = 14695981039346656037
    with Path(path).open(newline="") as f:
        for row in csv.DictReader(f):
            key, code = int(row["Id"]), int(row["Code"])
            assert key not in records and int(row["Parent"])>>32 == 204
            records[key] = (code, float(row["X"]), float(row["Y"]), float(row["Radius"]))
            for word in (key,code):
                value = ((value^word)*1099511628211) & ((1<<64)-1)
    assert (len(records),value) in ((7396,0xf34bbd3f3cd90e35),(341,0x83f1085767e76715))
    return records


def survey(records,visits,mark):
    # An index is used only for the test. Compare coverage to the direct
    # query at the saved position and the densest off-route anchor.
    bins = defaultdict(list)
    reach = max(row[3] for row in records.values())
    for key,(_,x,y,r) in records.items():
        assert 0<r<1.5
        bins[math.floor(x/12),math.floor(y/12)].append(key)

    def within(pos,radius,direct=False):
        x,y = pos
        def span(t):
            return range(math.floor((t-radius-reach)/12),math.floor((t+radius+reach)/12)+1)
        keys = records if direct else (k for i in span(x) for j in span(y) for k in bins.get((i,j),()))
        return frozenset(k for k in keys if (x-records[k][1])**2+(y-records[k][2])**2<=(radius+records[k][3])**2)

    def cost(keys):
        return tuple(sum(TIERS[records[key][0]][tier] for key in keys) for tier in range(4))

    walk = visits[0]+visits[1]
    print("movement samples", list(map(len,visits)), "mark",mark,"return",visits[1][0],"end",walk[-1])
    print("island",len(records),"forms",len(set(v[0] for v in records.values())),"triangles",cost(records))
    print("48m occupancy",len(set((i//4,j//4) for i,j in bins)))
    for radius in (12,24):
        away = max((len(within((12*i+6,12*j+6),radius)),(12*i+6,12*j+6))
                   for i,j in bins if i<0 or i>=12 or j< -4 or j>=4)
        assert within(away[1],radius)==within(away[1],radius,True)
        assert within(mark,radius)==within(mark,radius,True)
        seen = [within(p,radius) for p in walk]
        assert [within(p,radius) for p in reversed(walk)]==seen[::-1]
        first = max(range(len(walk)),key=lambda k:len(seen[k]))
        peak = max(cost(s)[0] for s in seen)
        other = within(away[1],radius)
        added = max(len(n-p) for p,n in zip(seen,seen[1:]))
        # Check each point at a tile change against a brute force union
        # from the opposite observer order. The saved position is repeated
        # on return. Keep real input separate from the simulated observer.
        assert within(visits[1][0],radius)==within(mark,radius)
        last = None
        for p,s in zip(walk,seen):
            tile = tuple(math.floor(t/12) for t in p)
            if tile!=last:
                direct = within(away[1],radius,True) | within(p,radius,True)
                assert s|other == direct
                last = tile
        print(radius,"m walk peak",len(seen[first]),"at",walk[first],"max L0",peak,
              "new since last location",added,"mark/return",len(within(mark,radius)),len(within(visits[1][0],radius)),
              "off-route",away,"tiers",cost(other),"two positions peak",max(len(other|s) for s in seen))
        for name,p in [("mark",mark),("away",away[1])]:
            print(name, sorted(Counter(records[k][0] for k in within(p,radius)).items()))


if __name__ == "__main__":
    survey(poses(sys.argv[2]),*route(sys.argv[1]))

"""Validate private Windward receipts. Does not infer appearance, sound or FPS."""
from pathlib import Path
import re
import sys

log = Path(sys.argv[1]).read_text(encoding="utf-8",errors="replace")
assert "WILDS_ROUTE FAIL" not in log and "WILDS_ROUTE DEFER" not in log
assert "Fatal error:" not in log and "Assertion failed:" not in log


def rows(event):
    return [dict(re.findall(r"(\w+)=([^ ]+)",line.split("WILDS_"+event+" ",1)[1]))
            for line in log.splitlines() if "WILDS_"+event+" " in line]


def numbers(event, key):
    return [float(row[key]) for row in rows(event)]


assert len(rows("SURVEY")) == 1, "expected one authority survey"
print("Authority survey ms",numbers("SURVEY","cost_ms"))
sites = [int(k) for k in numbers("SITE","kind")]
counts = [sites.count(i) for i in range(6)]
assert all(0 < n <= cap for n,cap in zip(counts,(3,7,7,6,7,3))), counts
population = sum(n*members for n,members in zip(counts,(6,1,5,11,3,1)))
print("Gull, thrush, copper, lantern, trout, rabbit sites",counts,"members",population)
assert set(numbers("REGIONS","census")) == {population}
assert max(numbers("VIEW","peakCreated")) <= len(sites)
print("Largest game-thread sample ms, groups created, vertex updates",
      *(max(numbers("VIEW",key)) for key in ("peakMs","peakCreated","peakVertices")))
print("Active full proxies min to max",min(numbers("REGIONS","fullProxy")),max(numbers("REGIONS","fullProxy")))
def alarm_between(begin, end, kind, target):
    section = log.split("WILDS_"+begin,1)[1].split("WILDS_"+end,1)[0]
    hits = [line for line in section.splitlines() if f"WILDS_ALARM kind={kind} " in line]
    assert len(hits)==1 and f"target={target} " in hits[0], (begin,hits)


if "WILDS_PAIR PASS" in log:
    alarm_between("PEER approach","PEER release",4,1)
    alarm_between("PEER release","PAIR PASS",4,0)
    if "WILDS_VISITOR walk" in log:
        assert "WILDS_VISITOR PASS " in log
        for visit,hold in (("walk",0),("block",1)):
            part=log.split("WILDS_VISITOR "+visit,1)[1].split("WILDS_VISITOR away",1)[0]
            events=[row for row in part.splitlines() if "WILDS_ALARM kind=5 " in row]
            assert len(events)>=2 and "target=1 " in events[0] and "target=0 " in events[1]
            assert "players=2 " in events[0] and f"hold={hold}" in events[0]
        print("PASS remote authority walker, escape and occupied landing")
    elif "-WildsVisitor" in log:
        raise AssertionError("missing remote walker exercise")
    print("PASS listen-server observation digest check")
else:
    assert "WILDS_ROUTE PASS" in log
    assert max(numbers("WALK","cm"))>100.
    alarm_between("FISH approach","FISH release",4,1)
    alarm_between("FISH release","SHOT pool-return",4,0)
    assert "WILDS_LENS displaced" not in log
    occupied=[int(row["occupied"]) for row in rows("PERCH") if "occupied" in row]
    if rows("SHOT thrush"):
        assert occupied==[1], "thrush took off before exposure"
    if rows("SHOT soar"):
        assert len(rows("SHOT soar"))==72
        assert {int(e["kind"]) for e in rows("CALL")}=={0,1}
        assert numbers("SHOT gull-hidden","fov")==numbers("SHOT gull-visible","fov")==[46.]
    assert numbers("SHOT pool-rain","rain")[0]>.01
    assert numbers("SHOT pool-night","sun")[0]<-4
    assert max(numbers("POOL","invalid"))==0, "rejected a live swimming pose"
    assert min(numbers("POOL","minBedCm"))>=4.59 and min(numbers("POOL","minSurfaceCm"))>=6.09
    print("Swimming checks, minimum center-to-bed and center-to-surface cm",
          max(numbers("POOL","checks")),min(numbers("POOL","minBedCm")),min(numbers("POOL","minSurfaceCm")))
    levels=[]
    floor=[]
    water=[]
    for stop in ("before","approach","return","rain","moon"):
        sample, = rows("CONTACT "+stop)
        assert int(sample["n"])==18 and min(float(sample[k]) for k in ("floor","immersed"))>=0., (stop,sample)
        levels.append(float(sample["meanZ"]))
        floor.append(float(sample["floor"]))
        water.append(float(sample["immersed"]))
    print("School mean vertical midpoint relative to site, cm",levels)
    # The retreat includes upstream motion. World Z can increase while
    # diving into a sloping stream. Use both local water boundaries.
    print("Minimum mesh-to-bed and immersion cm",floor,water)
    assert water[1]>max(water[0],water[2])+1. and floor[1]+1.<min(floor[0],floor[2])
    assert abs(water[2]-water[0])<1. and abs(floor[2]-floor[0])<1., "no recovery"
    for event in ("pool-before","pool-approach","pool-return","pool-rain","pool-night","gull","lantern"):
        assert "WILDS_SHOT "+event+" " in log,event
    assert min(numbers("VIEW","sun")) < -4 and max(numbers("VIEW","sun")) > 6.
    assert rows("CALL"), "no spatial call dispatch"
    print("Spatial call distances m", numbers("CALL","range_m"))
    print("PASS inspected telemetry. Camera stops and audio require separate review.")

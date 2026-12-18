"""Check actual authority edges for each requested group in a private run."""
import re
from pathlib import Path
import sys

text=Path(sys.argv[1]).read_text(encoding="utf-8",errors="replace")
assert "WILDS_ENCOUNTER completed" in text
assert not any(s in text for s in ("WILDS_ROUTE FAIL","WILDS_ROUTE DEFER","Fatal error:","Assertion failed:"))
names=("gulls","thrush","copper","lantern","trout","rabbit")
passed=[]
for k,name in enumerate(names):
    start=f"WILDS_BEGIN kind={k} "
    if start not in text:
        print(name,"absent")
        continue
    block=text.split(start,1)[1].split(f"WILDS_END kind={k}",1)[0]
    arrival,departure=block.split(f"WILDS_DEPART kind={k}",1)
    x,y=map(float,re.search(r"site=.*?x: ([-\d.]+), y: ([-\d.]+)",arrival).groups())
    def events(section):
        for line in section.splitlines():
            if f"WILDS_ALARM kind={k} " not in line:
                continue
            e=dict(re.findall(r"(\w+)=([-\d.]+)",line))
            if abs(float(e["x"])-x)<.2 and abs(float(e["y"])-y)<.2:
                yield int(e["target"]),int(e["cue"]),float(e["clock"])
    yaw=float(re.search(r"WILDS_AWAY kind=\d yaw=([\d.]+)",arrival).group(1))
    assert yaw>100., (name,yaw)
    close=list(events(arrival))
    after=list(events(departure))
    print(name,"near",close,"away",after)
    assert close and close[0][0]==1, "no player response from "+name
    assert (close+after)[-1][0]==0, "no release at "+name
    assert all(cue and (k!=0 or cue==1) and (k!=4 or cue==3)
               for target,cue,_ in close if target)
    if k!=0:
        assert after and after[-1][0]==0
    # These are actual individual poses submitted to the patch versus the
    # same motion evaluated at the very same clock without an alarm.
    poses=[]
    for line in block.splitlines():
        if f"WILDS_MOTION kind={k} " not in line:
            continue
        e={field:float(value) for field,value in re.findall(r"(\w+)=([-\d.]+)",line)}
        if abs(e["x"]-x)<.2 and abs(e["y"]-y)<.2:
            poses.append(e)
    near=[a for a in poses if a["target"]]
    calm=[a for a in poses if not a["target"]]
    print(name,"pose responses",[(int(a["count"]),a["z"],a["planar"],a["light"]) for a in poses])
    assert near and calm, (name,"missing rendered approach or recovery")
    assert any(a["behind"]==a["count"] for a in near), (name,"some subjects ahead of lens")
    assert all(a["count"]==(6,1,5,11,3,1)[k] for a in poses)
    assert all(abs(a["z"])+a["planar"]+abs(a["light"])<.01 for a in calm)
    checks=(lambda a:a["z"]>100, lambda a:a["z"]>40,
            lambda a:a["planar"]>25 and a["z"]>5,
            lambda a:a["planar"]>25 and a["light"]<0 and a["z"]<-5,
            lambda a:a["planar"]>1, lambda a:a["planar"]>=299.)
    assert any(checks[k](a) for a in near), (name,"no meaningful movement")
    passed.append(name)
assert len(passed)==6
print("PASS all six species. Matched host site, player approach, alarm, movement and recovery.")
def check_rabbit(section,hold):
    x,y=map(float,re.search(r"site=.*?x: ([-\d.]+), y: ([-\d.]+)",section).groups())
    def matching(tag):
        for line in section.splitlines():
            token="WILDS_LISTEN x=" if tag=="LISTEN" else f"WILDS_{tag} kind=5 "
            if token not in line:
                continue
            fields=dict(re.findall(r"(\w+)=([-\d.]+)",line))
            if abs(float(fields["x"])-x)<.2 and abs(float(fields["y"])-y)<.2:
                yield fields
    assert any(.12<float(a["age"])<.26 and float(a["moved"])<.01 and
               float(a["head"])<.01 for a in matching("LISTEN")), "no stationary alert"
    alarms=list(matching("ALARM"))
    assert alarms and alarms[0]["target"]=="1" and int(alarms[0]["hold"])==hold
    if hold:
        assert alarms[-1]["target"]=="0"
    responses=[float(row["planar"]) for row in matching("MOTION") if row["target"]=="1"]
    assert responses==([0.] if hold else [300.]),responses

blocked=text.split("WILDS_BLOCK ",1)[1].split("WILDS_UNBLOCK",1)[0]
check_rabbit(blocked,True)
delta=re.search(r"WILDS_BODY kind=5 stage=hold .*dx=([-\d.]+) dy=([-\d.]+)",blocked)
assert delta and sum(float(axis)**2 for axis in delta.groups())<.01
print("PASS rabbit held its ground while the landing was occupied")
walk=text.split("WILDS_MEADOW ",1)[1].split("WILDS_STROLL ",1)[0]
check_rabbit(walk,False)
assert float(re.search(r"WILDS_STROLL cm=([\d.]+)",text).group(1))>2200.
print("PASS clearing walk using V and W, first-person approach and escape")
footpath=text.split("WILDS_FOOTPATH ",1)[1]
travel=[float(cm) for cm in re.findall(r"WILDS_FOOTSTEP i=\d+ cm=([\d.]+)",footpath)]
assert len(travel)==8 and travel[-1]>600. and max(map(float,re.findall(r"eyeError=([\d.]+)",footpath)))<3.
assert max(abs(float(cm)) for cm in re.findall(r"lateral=([-\d.]+)",footpath))<75.
check_rabbit(footpath,False)
print("PASS forward walking trial, last sampled travel cm",travel[-1])

if "-WildsPause" in text or "WILDS_WATCH site=" in text:
    region=text.split("WILDS_WATCH ",1)[1].split("WILDS_AGAIN ",1)
    waiting,again=region[0].split("WILDS_RESUME ",1)
    def metric(block,key):
        return float(re.search(r"\b"+key+r"=([-\d.]+)",block).group(1))
    stop=waiting.split("WILDS_STOP ",1)[1]
    home=again.splitlines()[0]
    finished=region[1].splitlines()[0]
    assert 400.<metric(stop,"cm")<600.
    assert metric(home,"drift")<8. and 0.<=metric(home,"cm")<.1
    assert metric(home,"clock")-metric(stop,"clock")>=11.
    assert 299.<metric(stop.split("WILDS_COVER ",1)[1],"cm")<301.
    assert 299.<metric(finished,"cm")<301. and metric(finished,"travel")>100.
    frames=[l for l in region[0].splitlines() if "WILDS_FRAMING " in l]
    assert [int(metric(l,"i")) for l in frames]==[23]+list(range(85,312))
    assert all(metric(l,"yaw")<.45*metric(l,"fov") and
               metric(l,"pitch")<.25*metric(l,"fov") for l in frames)
    x,y=map(float,re.search(r"site=.*?x: ([-\d.]+), y: ([-\d.]+)",waiting).groups())
    edges=[]
    for segment in (waiting,again):
        for line in segment.splitlines():
            if "WILDS_ALARM kind=5 " in line and abs(metric(line,"x")-x)<.2 and abs(metric(line,"y")-y)<.2:
                edges.append((int(metric(line,"target")),metric(line,"clock")))
    assert [e[0] for e in edges]==[1,0,1],edges
    assert 3.5<edges[1][1]-metric(stop,"clock")<6.
    assert 0.<=edges[2][1]-metric(home,"clock")<.6
    print("PASS rabbit returned to the same site with the player stationary, then escaped again",edges)

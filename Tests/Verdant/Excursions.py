"""Read an isolated 24 Hz Wildwood encounter. Never give a loop credit for a transfer."""
from collections import Counter
from pathlib import Path
import math
import re
import sys


def approach(lead=28):
    # Player control returns at 408. Begin walking as the nearby resident
    # reaches the forest floor. No animal, player placement or time overrides.
    from Cove import book_route
    prefix=book_route("menu","Wildwood").split("820:Shot")[0]
    events=(
        "413:Input.+key V","414:Input.-key V","418:Genesis.BookRoute Watch",
        "428:Genesis.BookRoute ReadEye","432:Shot","444:Input.+key W",
        "454:Shot","464:Shot","474:Shot","484:Input.-key W",
        "487:Genesis.BookRoute ReadEye","488:Shot","496:Shot","504:Shot",
        "516:Shot","534:Shot","550:Shot","582:Input.+key S","625:Input.-key S",
        "670:Shot","856:Shot","1010:Shot","1170:Shot")
    # Shift both the walk and its observations together, preserving speed and distance.
    return prefix+",".join(f"{int(frame)+lead}:{cmd}" for frame,cmd in
                           (event.split(":",1) for event in events))


def follow():
    # Same approach through the first sight cue. Stop and face the next trunk
    # while the resident is still crossing. Only steer the player's view.
    start=approach().split("492:Shot")[0]
    assert start.endswith("482:Shot,")
    return start+(
        "486:Shot,489:Input.-key W,490:Shot,491:Genesis.BookRoute Ahead,"
        "493:Genesis.BookRoute ReadEye,494:Shot,497:Shot,500:Shot,503:Shot,"
        "506:Shot,509:Shot,512:Shot,516:Shot,524:Shot,540:Shot,565:Shot,"
        "580:Genesis.BookRoute Watch,582:Input.+key S,599:Input.-key S,"
        "670:Shot,856:Shot,1010:Shot,1170:Shot")


def inspect(text):
    assert "LogExit: Exiting" in text and "WILDWOOD_DISPLAY generation=8" in text
    assert not re.search("Fatal error|Ensure condition failed|: Error:|REGION_REJECT",text)
    routes, heard, alarms = {}, {}, set()
    changed, fled = set(), set()
    counts = Counter()
    for line in text.splitlines():
        event = re.search(r"WILDS_(CROSS|ENCOUNTER|CLIMB|ALARM) (.*)",line)
        if not event:
            continue
        what, body = event.groups()
        if what=="ALARM" and "kind=6 " not in body:
            continue
        fields = dict(re.findall(r"(\w+)=([^ ]+)",body))
        key = int(fields["key"])
        t = float(fields.get("t",fields.get("clock")))
        if what=="ENCOUNTER":
            if fields["sensed"]=="1" and float(fields["speed_mps"])>.12:
                heard[key] = t
            continue
        if what=="ALARM":
            if fields["target"]=="1" and heard.get(key)==t:
                alarms.add(key)
                counts["approaches"]+=1
            continue
        if what=="CLIMB":
            if fields["threat"]=="1" and heard.get(key)==t:
                counts["alarmed_climbs"]+=1
            continue
        if "source" in fields:
            routes[key] = (fields["source"],fields["target"],[],t)
            continue
        source, target, phases, start = routes[key]
        assert t>start
        if "phase" in fields:
            phase = int(fields["phase"])
            assert (phase==1 and not phases) or (phase in (2,3) and phases and phases[-1]!=3)
            phases.append(phase)
            counts[("","drops","bounds","ascents")[phase]]+=1
            if phase==2 and fields["threat"]=="1" and 0<=t-heard.get(key,-1)<.35:
                coords = re.findall(r"[XY]=([-\d.]+)",body)
                if len(coords)==4:
                    x,y,u,v = map(float,coords)
                    if math.hypot(x-u,y-v)>10:
                        fled.add(key)
        else:
            assert fields["landed"]==(target if fields["changed"]=="1" else source)
            assert phases[0]==1 and phases[-1]==3 and 2 in phases
            if fields["changed"]=="1":
                assert source!=target
                changed.add(key)
                counts["transfers"]+=1
            else:
                counts["returns"]+=1
            del routes[key]
    print(dict(counts),"animals changing trees",sorted(changed),"moving under alarm",sorted(fled))
    assert changed, "no completed inter-tree trip"
    assert alarms and fled, "approach or ground flight missing"
    return counts


if __name__=="__main__":
    if sys.argv[1]=="--follow":
        print(follow())
    elif sys.argv[1]=="--route":
        print(approach())
    else:
        inspect(Path(sys.argv[1]).read_text(errors="replace"))

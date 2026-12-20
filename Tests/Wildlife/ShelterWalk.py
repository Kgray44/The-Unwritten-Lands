"""Generate CSV commands or verify a Core BookRoute log. No launcher here.

Use a fresh private 24 Hz Development Editor profile with -LivingWilds
-WildsAudit -WarrenWalk and Core's ordinary menu review arguments. Interrupt
and Withdraw also need the fresh WoodlandFirst + WoodlandFreshSurvey +
WoodlandEarly physical trial. Control uses existing v2 without bodies.
Interrupt follows the first exit with normal N/B travel and a second visit
that tests stale and current withdrawal. Allow 3650 CSV frames for that route
or 1560 for a single visit. Keep the automatic photos in the private profile.
For grazing signs also pass -WarrenSigns -WildTravel to the Interrupt run
and --signs when checking its log. Review both eye photographs for legible
impressions and cuttings. The log confirms geometry and sight, not pixels.
For the V10 close view add -WarrenCover and check with --cover. This walks
up to the roof, looks away and returns to the chamber before retreating.
The second visit starts 1.8 m across the lane. Check photos separately.
Central cover does not mean every part is hidden from every angle.

For a late obstruction run use --mode Block and -WarrenBlock on the same
fresh physical trial, without the optional signs and cover flags. Allow
2160 frames at fixed 24 Hz. A transient Pawn-blocking query box is present
only after the last ordinary sense in a departing hop. This is a collision
fixture. No actor, save or asset change persists after it.
"""
import argparse
import math
import re
import sys
from pathlib import Path

KEYS = {"Wildwood": (2712963596, 1941026589, 1394687182), "Ridge": (2388174875,)}
PROOF = {"Wildwood": ("845b1ddb","935b84b7db428fe9",3),
         "Ridge": ("cdc194a5","d83e805d757882c0",1)}


def route(place, key, mode):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Verdant"))
    from Cove import book_route
    before, rest = book_route("menu", place).split("831:Input.+key W")
    require(bool(rest) and before.endswith("820:Shot,"), "menu timing changed")
    if mode=="Interrupt":
        before=before.replace("820:Shot,", "795:Input.+key K,796:Input.-key K,820:Shot,")
    cmds = [before.rstrip(","), "824:Input.+key V", "825:Input.-key V",
            f"831:Genesis.WarrenWalk {key} {mode}", "851:Genesis.BookRoute ReadEye", "852:Shot"]
    if mode == "Interrupt":
        cmds.extend(("1900:Genesis.BookRoute ReadEye","1901:Shot",
                     "1950:Input.+key N","1951:Input.-key N","2170:Shot",
                     "2190:Input.+key F5","2191:Input.-key F5","2680:Shot",
                     f"2690:Genesis.WarrenWalk {key} Withdraw","2720:Genesis.BookRoute ReadEye",
                     "3110:Shot"))
    else:
        cmds.append("1880:Shot" if mode=="Block" else "1270:Shot")
    # Leave five more seconds after navigation and another five after
    # destination selection. Keep the actual walking intervals identical.
    # The return survey also needs the complete first-growth pass.
    def delayed(item):
        frame, command = item.split(":", 1)
        tick = int(frame)
        delay = 480 if tick >= 2440 else 240 if tick >= 795 else 120 if tick >= 279 else 0
        return f"{tick + delay}:{command}"
    return ",".join(delayed(item) for item in ",".join(cmds).split(","))


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def only(pattern, data):
    found = re.findall(pattern, data)
    require(len(found) == 1, pattern)
    return found[0]


def obstruction(trace, key, generation):
    armed,end,sense,left,hit=map(float, only(
        rf"WILDS_BLOCK armed={key} generation={generation} clock=([\d.]+) end=([\d.]+) sense=([\d.]+) "
        r"remaining_cm=([\d.]+) hit=([\d.]+)",trace))
    prev,stop,length=map(float, only(
        rf"WILDS_STEP_STOP key={key} generation={generation} phase=4 previous=([\d.]+) "
        r"clock=([\d.]+) segment_cm=([\d.]+)",trace))
    removed=float(only(rf"WILDS_BLOCK removed={key} generation={generation} clock=([\d.]+)",trace))
    require(armed<=prev<stop<sense and armed<end<sense and 0<stop-prev<.05 and
            6<=left<=10 and 0<hit<1 and 0<length<12, "late hit timing or reach")
    require(3.49<removed-stop<11., "quiet period not exercised")
    marks=[f"WILDS_BLOCK armed={key} ",f"WILDS_STEP_STOP key={key} ",
           "WILDS_WALK event=stopped ",f"WILDS_WARREN key={key} ",
           f"WILDS_HIDE key={key} generation={generation} ",
           f"WILDS_OBSTRUCTION key={key} generation={generation} phase=3 plan=4 response=2",
           "WILDS_WALK event=blocked ",f"WILDS_BLOCK removed={key} ",
           "WILDS_WALK event=clear ",f"WILDS_EXIT key={key} generation={generation} "]
    cursor=0
    for mark in marks:
        pos=trace.find(mark,cursor)
        require(pos>=0, "missing or out of order "+mark)
        cursor=pos+len(mark)
    require(trace.count(f"WILDS_EXIT key={key} ")==1 and
            trace.count(f"WILDS_STEP_STOP key={key} ")==1 and
            trace.count(f"WILDS_BLOCK armed={key} ")==1, "unexpected exit, stop or obstacle")


def approach(data, trace, key, phases):
    # Plan clips each approach hop at 1.65 m. Verify extra hops against
    # the measured mouth before comparing the subsequent state transitions.
    count = next((i for i,p in enumerate(phases) if p[1] != "1"),len(phases))
    require(1 <= count <= 3 and count < len(phases) and phases[count][1] == "2", "approach order")
    if count == 1:
        return phases
    x,y,u,v = map(float, only(
        rf"WILDS_MOUTH id={phases[0][0]} tree=\d+ key={key} lip=([-\d.]+),([-\d.]+),[-\d.]+ "
        r"out=([-\d.]+),([-\d.]+)",data))
    target = (100*x+55*u,100*y+55*v)
    point = r"X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)"
    steps = re.findall(rf"WILDS_WARREN key={key} id={phases[0][0]} phase=1 clock=[\d.]+ "
                       rf"from={point} to={point}",trace)
    require(len(steps)==count,"missing hop positions")
    prior = None
    for i,row in enumerate(steps):
        a,b,c,d,e,f = map(float,row)
        if prior is not None:
            require(math.dist(prior,(a,b,c)) <= .01, "discontinuous approach")
        remaining = math.dist((a,b),target)
        require(remaining > 0 and float(phases[i][2]) < float(phases[i+1][2]), "approach progress")
        scale = min(1.,165./remaining)
        expected = (a+(target[0]-a)*scale,b+(target[1]-b)*scale)
        require(math.dist(expected,(d,e)) < .03 and (remaining>165.) == (i<count-1),
                "wrong approach stride")
        prior = d,e,f
    start = re.search(rf"WILDS_WARREN key={key} id={phases[0][0]} phase=2 clock=[\d.]+ from={point}",trace)
    require(start and math.dist(prior,tuple(map(float,start.groups()))) <= .01,"entry gap")
    return phases[count-1:]


def visit(data, key, mode, place):
    digest, stamp, residents = PROOF[place]
    tag = f"WILDS_WALK start={key} mode={mode} "
    generation, start = only(tag + r"generation=(\d+) clock=([\d.]+)", data)
    trace = data.split(tag)[1].split("WILDS_WALK stop=")[0]
    stop = only(r"WILDS_WALK stop=(\w+) key="+str(key)+r" clock=([\d.]+)", data)
    require(stop[0] == "pass" and 0 < float(stop[1])-float(start) <= 43.1, "walk did not finish")
    events = re.findall(r"WILDS_WALK event=(\w+) key="+str(key)+" generation="+generation+
                        r" clock=([\d.]+) player=([-\d.]+) gap=([\d.]+) stage=(\d+)", trace)
    names = [e[0] for e in events]
    if mode == "Control":
        require(generation == "0" and names == ["flight"] and "WILDS_COVER begin=" not in data and
                "WILDS_WARREN " not in data and re.search(
                    rf"WILDS_BOUND key={key} .*?escape=1 .*?visitors=[1-9]", trace), "uncertified fallback")
        return 0
    begin = "WILDS_COVER begin="+generation
    source = only(begin+r" source=(\d+) digest="+digest+" receipt="+stamp+" residents="+str(residents), data)
    require(0 < int(source) < int(generation) and data.index(begin)<data.index(tag), "wrong live generation")
    require("WOODLAND_EARLY " in data and "WOODLAND_FIRST preview=1" in data, "missing fresh hold")
    if place == "Ridge":
        require("WOODLAND_LANE key=1103724533 station=0 " in data, "lost Ridge veto")
    phases = re.findall(rf"WILDS_WARREN key={key} id=(\d+) phase=(\d+) clock=([\d.]+)",trace)
    require(len({p[0] for p in phases})==1, "resident identity")
    phases=approach(data,trace,key,phases)
    require(f"WILDS_MOUTH id={phases[0][0]} " in data and
            re.search(rf"WILDS_MOUTH id={phases[0][0]} tree=\d+ key={key} ",data), "resident changed")
    require(names[:2]==["inside","guarded"] and all(e[4]=="3" and float(e[3])<8 for e in events[:2])
            and float(events[1][1])-float(events[0][1])>=.999, "did not remain under cover")
    drops=re.findall("WILDS_COVER end="+generation+" residents="+str(residents)+r" clock=([\d.]+)",data)
    require(len(drops)==1, "missing complete withdrawal")
    if mode=="Withdraw":
        require(names==["inside","guarded","revoked"] and events[-1][4]=="0" and
                "WILDS_COVER end="+generation+" " in trace and len(phases)==2,"revocation")
        require(f"WILDS_WARREN key={key} " not in data.split("WILDS_WALK stop=pass")[1],"stale leg")
    elif mode=="Block":
        require(names==["inside","guarded","turn","stopped","blocked","clear","outside"] and
                [e[4] for e in events]==list("3345340"),"obstruction sequence")
        require([p[1] for p in phases]==list("12424") and
                all(float(e[3])>=7.95 for e in events[2:6]),"obstruction movement or visitor")
        require(float(drops[0])>=float(stop[1]) and "WILDS_COVER end=" not in trace,"lost body")
        obstruction(trace,key,generation)
    else:
        require(names==["inside","guarded","turn","interrupted","clear","outside"],"interruption")
        require([e[4] for e in events]==["3","3","4","3","4","0"],"wrong state sequence")
        require(float(events[2][3])>=7.95 and float(events[3][3])<7.5 and
                float(events[4][3])>=7.95 and float(events[4][1])-float(events[3][1])>=3.49,"unsafe exit")
        require([p[1] for p in phases] in (list("12424"),list("1244")),"interrupted movement")
        hidden=re.findall(rf"WILDS_HIDE key={key} generation={generation} clock=[\d.]+ along=([-\d.]+)",trace)
        require(len(hidden)==2 and all(abs(float(v)+.52)<.031 for v in hidden),"pocket")
        require(f"WILDS_EXIT key={key} generation={generation} " in trace and
                float(drops[0])>=float(stop[1]) and "WILDS_COVER end=" not in trace,"lost body")
    return int(generation)


def sign(data, key, place, generation):
    digest = PROOF[place][0]
    animal, site, pattern, x, y, z = only(
        rf"WILDS_SIGN key={key} animal=(\d+) site=(\d+) pattern=(\d+) digest={digest} "
        r"xyz=([-\d.]+),([-\d.]+),([-\d.]+) vertices=406\b", data)
    tree, mx, my, dx, dy = only(
        rf"WILDS_MOUTH id={site} tree=(\d+) key={key} lip=([-\d.]+),([-\d.]+),[-\d.]+ "
        r"out=([-\d.]+),([-\d.]+)", data)
    for anchor, mouth, axis in ((x,mx,dx),(y,my,dy)):
        require(abs(float(anchor)-100*(float(mouth)+1.6*float(axis))) < .01, "wrong feed anchor")
    trace=data.split(f"WILDS_WALK start={key} ")[1].split("WILDS_WALK stop=")[0]
    require(re.search(rf"WILDS_PATH kind=5 id={animal} .*? valid=1 ",trace), "no live rabbit")
    pause=trace.split("WILDS_WALK event=inside ")[1].split("WILDS_WALK event=guarded ")[0]
    eye=rf"WILDS_SIGN_EYE key={key} animal={animal} site={site} generation={generation} "
    dot=only(eye+r"dot=([-\d.]+) clear=1", pause)
    require(float(dot)>.98 and data.index(f"WILDS_SIGN key={key} ") < data.index(f"WILDS_SIGN_EYE key={key} "),
            "no approach sightline")
    return animal, site, tree, pattern, x, y, z


def cover(data, key, generation, lateral, place):
    # Require the exact live 454 packet. The 451 log has a different
    # aperture and no resident. A walk or a blocked ray alone cannot pass.
    installed = re.findall(r"WILDS_CHAMBER key=(\d+) event=(\d+) generation="+str(generation)+
                           r" instance=(\d+) turn_cm=23 rear_cm=([\d.]+)",data)
    require(len(installed)==len(KEYS[place]) and {int(i[0]) for i in installed}==set(KEYS[place])
            and len({i[2] for i in installed})==len(installed), "missing or duplicate physical body")
    for resident, site, _, rear in installed:
        require(site!="9537249463940356182" and 90<=float(rear)<=118 and
                re.search(rf"WILDS_MOUTH id={site} tree=\d+ key={resident} ",data), "wrong backstop")
    site=next(i[1] for i in installed if int(i[0])==key)
    angle=only(rf"WILDS_ANGLE key={key} generation={generation} lateral=([-\d.]+)",data)
    require(abs(float(angle)-lateral)<.06, "wrong approach")
    walk=data.split(f"WILDS_WALK start={key} ")[1].split("WILDS_WALK stop=")[0]
    trace=walk.split("WILDS_WALK event=guarded ")[0]
    crossings=re.findall(rf"WILDS_PASSAGE key={key} generation={generation} inward=(\d) along=([-\d.]+)",walk)
    require([i[0] for i in crossings]==(["1","0"] if not lateral else ["1"]) and
            all(abs(float(i[1]))<=.31 for i in crossings),"missing low passage")
    results=re.findall(rf"WILDS_SCREEN view=(\w+) key={key} generation={generation} event={site} "
                       r"wood=(\d+) centre=(\d+) clear=(\d+) other=(\d+)",trace)
    require([r[0] for r in results]==["approach","roof","return"],"missing physical inspection")
    for view, wood, centre, clear, other in results:
        require(int(wood)+int(clear)+int(other)==18 and int(centre)<=int(wood),"ray counts")
        if view=="approach":
            require(int(clear)>0,"no view into entrance")
        else:
            require(centre=="2","chamber centre exposed")
    dot,held=only(rf"WILDS_UNSEEN key={key} generation={generation} dot=([-\d.]+) held=([\d.]+)",
                  trace.split("WILDS_SCREEN view=roof ")[1].split("WILDS_SCREEN view=return ")[0])
    require(float(dot)<=-.4 and float(held)>=.75, "no sustained turn away")
    return site


def verify(text, place, key, mode, signs=False, physical=False):
    require("LogExit: Exiting." in text and not re.search(
        r"WILDS_WALK reject|WILDS_WALK stop=(?!pass)|Fatal error|Ensure condition|: Error:|REGION_REJECT", text),
        "failed or incomplete editor run")
    require(not (signs or physical) or mode=="Interrupt","sign and cover checks require two visits")
    segments = text.split("VALLEY_GENESIS recipe=8")[1:]
    require(len(segments)==(2 if mode=="Interrupt" else 1), "unexpected visit count")
    first=visit(segments[0],key,mode,place)
    if mode=="Interrupt":
        second=visit(segments[1],key,"Withdraw",place)
        require(second>first, "stale on return")
        if physical:
            require(cover(segments[0],key,first,0.,place)==cover(segments[1],key,second,1.8,place),
                    "different chamber on return")
        if signs:
            require(sign(segments[0],key,place,first)==sign(segments[1],key,place,second),
                    "changed resident, patch or ground")
        returns=re.findall(r"VALLEY_RETURN action=visited version=8 id=(\w+) digest=(\w+)",text)
        require(len(returns)==2 and returns[0]==returns[1] and returns[0][1]==PROOF[place][0] and
                "VALLEY_RETURN action=visited version=7 " in segments[0], "missing actual return")


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("place",choices=KEYS)
    p.add_argument("--key",type=int)
    p.add_argument("--mode",choices=("Interrupt","Control","Withdraw","Block"),default="Interrupt")
    p.add_argument("--check",type=Path)
    p.add_argument("--signs",action="store_true")
    p.add_argument("--cover",action="store_true")
    a=p.parse_args()
    key=a.key if a.key is not None else KEYS[a.place][0]
    if key not in KEYS[a.place]:
        p.error("not an eligible resident")
    if (a.signs or a.cover) and (not a.check or a.mode!="Interrupt"):
        p.error("--signs and --cover require --check on an Interrupt return")
    if a.check:
        verify(a.check.read_text(errors="replace"),a.place,key,a.mode,a.signs,a.cover)
        print("PASS",a.place,key,a.mode,"with signs" if a.signs else "", "with cover" if a.cover else "")
    else:
        print(route(a.place,key,a.mode))

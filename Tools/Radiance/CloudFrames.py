"""RQ06. Check a moving world clock and the actual game-thread material instance."""
import cmath
import math
import re

from CloudTravel import link


def values(row, name, size):
    parts = tuple(map(float, row[name].split(",")))
    if len(parts) != size or not all(map(math.isfinite, parts)):
        raise ValueError(name)
    return parts


def inspect(text, schedule, host, views, material, eyes, meters):
    _, (r,g,b,a) = link(text)
    commands = re.findall(r"RAD_SKY f=(\d+) command=(\w+) baseline=([01])", text)
    if ([name for _,name,_ in commands] != [name for _,name in schedule] or
            len({mode for _,_,mode in commands}) != 1):
        raise ValueError("Changed sky edits")
    baseline = commands[0][2] == "1"
    frames = sorted(host)
    if (not frames or frames != sorted(eyes) or [f for f in frames if f%24==1] != sorted(meters) or frames != sorted(material) or frames != sorted(views) or
            frames != list(range(frames[0], frames[-1]+1))):
        raise ValueError("Missing material samples")
    changes = []
    for line in re.findall(r"\bRAD_CLOUD_EDIT ([^\r\n]+)",text):
        pairs = [word.partition("=") for word in line.split()]
        row = {k:v for k,sep,v in pairs if sep}
        if len(row)!=len(pairs) or not {"now","old","new"}<=row.keys():
            raise ValueError("Malformed cloud edit")
        changes.append(row)
    if len(changes) != (0 if baseline else len(commands)-1):
        raise ValueError("Wrong edit path")
    base = complex(6,2)
    turned = base * cmath.exp(math.radians(5)*1j)
    states = [(base,1.), (base,1.1), (turned,1.1), (turned,0.), (base,1.)]
    edits = [int(f) for f,_,_ in commands]
    if len(edits)!=len(states) or edits[0]>=frames[0] or not all(y-x>=16 for x,y in zip(edits,edits[1:])):
        raise ValueError("Missing holds")
    last = None
    observed = []
    peak = 0.
    exposures = []
    for f in frames:
        m, h, v = material[f],host[f],views[f]
        if m["read"]!="1" or h["view"]!="0" or h["first"]!="0" or v["cut"]!="0":
            raise ValueError("Wrong view or material")
        if max(abs(values(h,k,1)[0]) for k in ("vx","vy","yaw")) > .1:
            raise ValueError("Moved during hold")
        if f in meters:
            meter = meters[f]
            if (values(meter,"low",1)!=(-4.5,) or values(meter,"high",1)!=(-4.5,) or meter["key"]!=v["key"]):
                raise ValueError("Unmatched fixed meter")
        if any(v[k]!=views[frames[0]][k] for k in ("key","fov","primary","aa","output","blur","hdr")):
            raise ValueError("Render settings changed")
        for key, limit in (("eye",.1), ("aim",.01)):
            if math.dist(values(eyes[f],key,3), values(eyes[frames[0]],key,3))>limit:
                raise ValueError("Unsteady viewpoint")
        exposures.append(values(v,"exposure",1)[0])
        now, travel, drift = (values(m,k,1)[0] for k in ("now","travel","drift"))
        wind = complex(*values(m,"wind",2))
        x,y,z,w = values(m,"rgba",4)
        if now <= 0 or abs(z-b)>1e-6 or abs(w-a)>1e-6:
            raise ValueError("Invalid clock or modified material channels")
        i = len(observed)-1
        if i<0 or abs(wind-states[i][0])>1e-6 or abs(drift-states[i][1])>1e-6:
            i += 1
            if (i>=len(states) or abs(wind-states[i][0])>1e-6 or abs(drift-states[i][1])>1e-6 or
                    (i and not 0<=f-edits[i]<=1)):
                raise ValueError(f"Incorrect wind state at {f}")
            observed.append(f)
        if last is not None and (not 0<now-last[0]<.1 or not 0<travel-last[1]<.3):
            raise ValueError("World clock stalled or skipped")
        if baseline or last is None:
            expected = wind*drift*travel
        elif f == observed[-1]:
            # A console edge can arrive at either end of an island tick.
            change = changes[i-1]
            stamp, = values(change,"now",1)
            ox,oy,od,ot = values(change,"old",4)
            nx,ny,nd,nt = values(change,"new",4)
            if not (last[0]-1e-7<=stamp<=now+1e-7 and last[1]-1e-7<=ot<=travel+1e-7 and
                    abs(ot-nt)<1e-7 and abs(complex(ox,oy)-last[2])<1e-6 and abs(od-last[3])<1e-6 and
                    abs(complex(nx,ny)-wind)<1e-6 and abs(nd-drift)<1e-6):
                raise ValueError("Edit outside sampled interval or wrong wind")
            expected += last[2]*last[3]*(ot-last[1]) + wind*drift*(travel-nt)
        else:
            expected += wind*drift*(travel-last[1])
        actual = complex(x,y)*now*6.32455532/math.hypot(r,g)
        error = abs(actual-expected)
        if error>max(.0002,2e-7*abs(expected)):
            raise ValueError(f"Applied travel mismatch at {f} by {error}")
        peak=max(peak,error)
        last=now,travel,wind,drift
    if len(observed)!=len(states) or frames[-1]-observed[-1]<16:
        raise ValueError("Missing restored sky")
    if min(exposures)<=0 or max(exposures)/min(exposures)>1.001:
        raise ValueError("Fixed exposure required")
    return dict(baseline=baseline, first=observed, max_error=peak)

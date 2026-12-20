"""RQ06 solo tuning. Independent material-coordinate fixtures, no weather writer.

Use the two active material channels as XY. Report errors in equivalent
seconds at default steady drift. This is not a projected shadow distance.
"""
import argparse
from dataclasses import dataclass,replace
import math
from pathlib import Path
import re
import struct

WIND = complex(6.,2.)
SCALE = 6.32455532


def f32(v):
    return struct.unpack("<f",struct.pack("<f",v))[0]


def link(text):
    rows = re.findall(r"GENESIS_CLOUD linked key=(\w+) initial=\(R=([^,]+),G=([^,]+),B=([^,]+),A=([^)]+)\)",text)
    if len(rows)!=1 or rows[0][0] not in ("Layout_WindControls","CloudWind"):
        raise ValueError("need one recognized cloud link")
    key,r,g,b,a = rows[0]
    values = tuple(map(float,(r,g,b,a)))
    if not all(map(math.isfinite,values)) or not math.hypot(*values[:2]):
        raise ValueError("invalid cloud vector")
    return key,values


@dataclass(frozen=True)
class Control:
    wind: complex = WIND
    drift: float = 1.
    multiplier: float = f32(2.1)
    rise: float = 7.


def exposure(age,rise):
    """Test-only rising front from rest. Two Gauss points integrate its cubic exactly."""
    if not (math.isfinite(age) and age>=0. and 3.<=rise<=120.):
        raise ValueError("invalid ramp fixture")
    end = min(age,rise)
    a = end/(2.*rise)
    nodes = (a*(1.-1./math.sqrt(3)),a*(1.+1./math.sqrt(3)))
    return max(0.,age-rise)+.5*end*sum(x*x*(3.-2.*x) for x in nodes)


def product(control,t,start=None,held=None):
    """Raw XY in project units before the fixed authored material multiplier."""
    if not (math.isfinite(t) and t>=0) or (held is not None and start is not None):
        raise ValueError("invalid or conflicting clocks")
    if held is not None:
        travel = held
    elif start is not None:
        travel = t+.6*(control.multiplier-1.)*exposure(t-start,control.rise)
    else:
        travel = t
    return control.wind*(control.drift*travel)


def packed(xy,now,gain):
    """Float MID parameters times a float game clock. No GPU precision claim."""
    if not (now>=.001 and gain>0 and math.isfinite(now+gain)):
        raise ValueError("unusable clock or authored wind")
    def channel(value):
        return f32(f32(value*gain/(now*SCALE))*f32(now))
    return complex(channel(xy.real),channel(xy.imag))


def independent(events,gain):
    """Accumulate only displacement between successive edits, including paused edits.

    Each event is (local clock, raw position just before edit, raw just after).
    The oracle sums traveled increments. The trial carries an XY correction.
    No time integration on every game frame or feed into shared rainfall.
    """
    prior,offset,expected = 0j,0j,0j
    last = 0.
    results = []
    for now,before,after in events:
        if now<last or not math.isfinite(abs(before)+abs(after)):
            raise ValueError("world changed or bad event")
        expected += before-prior
        p = packed(before+offset,now,gain)
        offset += before-after
        q = packed(after+offset,now,gain)
        results.append(dict(old_jump=abs(packed(after,now,gain)-packed(before,now,gain))/gain,
                            new_jump=abs(q-p)/gain,oracle_error=abs(after+offset-expected)/SCALE,
                            float_error=abs(q/gain-expected/SCALE)))
        prior,last = after,now
    return results


def cases(gain):
    base = Control()
    angle = math.radians(5.)
    turn = replace(base,wind=WIND*complex(math.cos(angle),math.sin(angle)))
    drift = replace(base,drift=f32(1.1))
    faster = replace(base,wind=WIND*(1.+.5/abs(WIND)))
    multiplier = replace(base,multiplier=f32(base.multiplier+f32(.1)))
    rise = replace(base,rise=8.)
    off = replace(base,drift=0.)
    events = {
        "drift":(drift,{}), "base":(faster,{}), "bearing":(turn,{}),
        "stop":(off,{}), "multiplier_after_rise":(multiplier,dict(start=300.)),
        "rise_after_rise":(rise,dict(start=300.)), "rise_mid":(rise,dict(start=596.5)),
        "profile_rise":(rise,dict(held=720.)), "profile_drift":(drift,dict(held=720.))}
    result = {}
    for name,(trial,kwargs) in events.items():
        a,b = (product(v,600.,**kwargs) for v in (base,trial))
        result[name] = independent([(600.,a,b)],gain)[0]

    # Three same-clock changes, a stopped interval, more movement and a
    # full reset of the solo controls. The shared time never rewinds.
    changes = [(600.,drift),(600.,turn),(600.,off),(660.,turn),(680.,base),(900.,base)]
    rows = []
    current = base
    for now,target in changes:
        rows.append((now,product(current,now),product(target,now)))
        current = target
    return result,independent(rows,gain)


def precision(gain,hz,elapsed):
    """One edit to zero drift, then a stationary 10 s hold at the new rate."""
    if hz not in (24,60) or not .001<=elapsed<=86400:
        raise ValueError("invalid hold")
    phase = WIND*elapsed
    origin = packed(phase,elapsed,gain)
    errors = [abs(packed(phase,elapsed+i/hz,gain)-origin)/gain for i in range(10*hz+1)]
    return max(errors)


if __name__=="__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log",type=Path,help="one closed log for the authored RG baseline")
    args = cli.parse_args()
    key,vector = link(args.log.read_text(encoding="utf-8-sig",errors="replace"))
    print("Observed link",key,vector)
    strength = math.hypot(*vector[:2])
    settings,repeat = cases(strength)
    print("Fixture at 600 s, jumps and errors in equivalent seconds")
    for name,row in settings.items():
        print(name,*(f"{k}={v:.9g}" for k,v in row.items()))
    print("Multiple edits and restore, maxima", {k:max(r[k] for r in repeat) for k in repeat[0]})
    for t in (600,3600,14400):
        for hz in (24,60):
            print("Zero drift hold",t,hz,"max_seconds",precision(strength,hz,t))

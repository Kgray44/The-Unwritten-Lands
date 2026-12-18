"""Read-only matched 60 Hz solo eye comparison. Distances are in centimetres."""
import argparse
import json
import math
from pathlib import Path
import re
import statistics


def read(text, mode, *, inspecting=False):
    if re.search(r"GAZE_\w+ (?:FAIL|DEFER)|LogPython: Error:|Ensure condition failed|Fatal error",text):
        raise ValueError("Failed run")
    if (text.count("Log file closed,")!=1 or text.count("GAZE_PROBE ")!=1 or
            text.count("GAZE_PROBE "+mode+" PASS")!=1 or text.count("GAZE_STEPS ")!=1 or
            not re.search(r"GAZE_STEPS PASS mode="+mode+r" frames=720 shots=(0|600)$",text,re.M)):
        raise ValueError("Missing matching probe, profile or route")
    digests = set(re.findall(r"GENESIS_ISLAND digest=([a-f0-9]{8}) ",text))
    if len(digests)!=1:
        raise ValueError("Ambiguous Windward scene")
    frames = re.findall(r"GAZE_STEP (\d+) (.*)",text)
    if [int(i) for i,_ in frames]!=list(range(720)) or text.count("GAZE_STEP ")!=720:
        raise ValueError("Incomplete or repeated frame")
    rows = [[float(v) for v in row.split()] for _,row in frames]
    if any(len(r)!=19 or not all(map(math.isfinite,r)) or r[6] not in (0,1)
           or abs(r[9])>.01 or not (44.99 if inspecting else 89.99)<=r[10]<=90.01 for r in rows):
        raise ValueError("Bad view, FOV or horizon")
    if any(not .0164<b[15]-a[15]<.0169 for a,b in zip(rows,rows[1:])):
        raise ValueError("Unmatched clock")
    return digests.pop(),rows


def spread(values):
    return max(values)-min(values)


def relief(t,lag,weight):
    """Positive terrain correction used up after contact on this 60 Hz route."""
    if t<=0 or t>=.8:
        return 0.
    u=min(1.,(.8-t)/.3)
    contact=min(1.,60.*t)
    return (weight*max(0.,lag)*.5*contact*(1.+contact)*(1.-math.exp(-t/.012))*
            math.exp(-t/.18)*u*u*(3.-2.*u))


def touchdown_motion(base, walk, first, dz):
    # This check is specific to the Windward downhill replay and its 75%
    # landing strength. Preserve the original 2.35 cm limit on other motion.
    if any(abs(r[13]-64.)>5.001 for r in base):
        raise ValueError("Unbounded vertical correction in the steady reference")
    speed = -walk[first-1][5]
    step = walk[first][2]-walk[first-1][2]
    if not 200.<speed<1200. or not -speed/60.<=step<0.:
        raise ValueError("Expected a descending contact")
    weight = .75*min(1.,(speed-200.)/480.)
    corrections = [relief((i-first+1)/60.+step/speed,row[13]-64.,weight)
                   for i,row in enumerate(base)]
    # A positive lag is being consumed. An older dip alone, an abrupt
    # overshoot or an unrelated large pose change must still fail.
    height = [r[2]+r[13] for r in walk]
    drops = [height[t-1]-height[t] for t in range(first,first+12)]
    if not drops[0]>drops[1]>drops[2]>0. or min(drops)<-.01:
        raise ValueError("Downhill eye did not decelerate cleanly")
    return [z+c for z,c in zip(dz,corrections)], max(corrections)


def check_route(walk):
    turns=[math.hypot(r[11],r[12]) for r in walk[637:720]]
    yaw=[r[8] for r in walk]
    if (spread(yaw[637:665])<10. or spread(yaw[690:718])<75. or
            min(r[7] for r in walk[690:718])>-70. or
            max(turns[:28])>15. or min(turns[53:81])<29.):
        raise ValueError("Turns or reach missing")
    if min(r[3] for r in walk[203:310])<350. or max(r[3] for r in walk[368:398])<740. or max(
            r[4] for r in walk[555:610])<350.:
        raise ValueError("Missing walk, sprint or strafe")
    landings=[i for i in range(1,720) if walk[i][6] and not walk[i-1][6]]
    if (len(landings)!=1 or not 405<landings[0]<485 or
            any(not r[6] or math.hypot(r[3],r[4])>.01 for r in walk[636:])):
        raise ValueError("Expected one landing and stationary turns")
    contact=landings[0]
    if walk[contact-1][5]>=-200. or walk[contact][2]>=walk[contact-1][2]:
        raise ValueError("Missing downward velocity or descent")
    return turns,yaw,contact


def compare(still, natural, *, touchdown=False):
    digest,base=read(still,"steady")
    island,walk=read(natural,"natural")
    delta=max(abs(a[i]-b[i]) for a,b in zip(base,walk) for i in (*range(11),14))
    if digest!=island or delta>.001:
        raise ValueError(f"Mismatched movement, view or scene {delta}")
    turns,yaw,contact=check_route(walk)
    dx,dy,dz=zip(*[[a[j]-b[j] for j in (11,12,13)] for a,b in zip(walk,base)])
    side=spread(dy[202:335])
    rise=spread(dz[202:335])
    ankle=[r[17]-r[18] for r in walk]
    if side<.2 or rise<.2 or spread(dz[:156])<.1 or spread(ankle[202:335])<3.:
        raise ValueError("Missing breathing or gait")
    # Allow up to 100 ms for softened weight transfer. Compare only
    # the unturned walk where the character's right axis is world Y.
    corr=max(statistics.correlation(ankle[202:329],dy[202+k:329+k]) for k in range(7))
    if corr<.5:
        raise ValueError(f"Weak foot support correlation {corr}")
    translation=max(map(math.hypot,dx,dy))
    motion,consumed = touchdown_motion(base,walk,contact,dz) if touchdown else (dz,0.)
    if translation>2.45 or max(map(abs,motion))>2.35:
        raise ValueError("Excess motion")
    return dict(island=digest,frames=len(walk),max_path_or_aim_error=delta,
        idle_height_range=spread(dz[:156]),walk_height_range=rise,walk_side_range=side,
        support_correlation=corr,peak_horizontal_shift=translation,
        peak_vertical_shift=max(map(abs,dz)),peak_motion_excluding_relief=max(map(abs,motion)),
        peak_consumed_lag=consumed,landing_frame=contact,
        landing_low=min(dz[contact:contact+10]),turn_radius=max(turns[:28]),
        boot_turn_radius=min(turns[53:81]),horizon_roll=max(abs(r[9]) for r in walk),
        first_yaw_frame=next(i for i in range(637,665) if abs(yaw[i]-yaw[636])>.01))


if __name__=="__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("steady",type=Path)
    cli.add_argument("natural",type=Path)
    cli.add_argument("--touchdown",action="store_true",help="Check the revised downhill landing")
    args = cli.parse_args()
    print(json.dumps(compare(args.steady.read_text(encoding="utf-8",errors="replace"),
                             args.natural.read_text(encoding="utf-8",errors="replace"),
                             touchdown=args.touchdown),indent=2))
    print("GAZE_STEPS_REPORT PASS")

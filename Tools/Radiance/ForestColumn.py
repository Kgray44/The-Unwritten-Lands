"""Single-scatter envelope and matched Wildwood check. No visibility or timing inference."""
import argparse
import math
import re
from pathlib import Path

import Daylight as old
from FogGrid import grid


def response(elevation, density, *, rain=0., wet=0., day=1., base=1., second=0., quality=1.):
    """Dry Golden Coast and ordinary key, assuming stock phase .2 and scatter 1."""
    low=old.ramp(1.,7.,elevation)*(1.-old.ramp(14.,46.,elevation))
    weight=quality*low*day*(1.-old.ramp(.05,.75,rain))
    limit=min(3.8*base,.034/density) if density>0 and second==0 else base
    scale=base+weight*max(0.,limit-base)
    phase=old.phase(.2,day,rain)+.08*weight*old.ramp(.12,.90,day)*(1.-old.ramp(.15,.80,rain))
    scatter=old.gain(elevation,True,rain,wet,day)+.75*weight
    return scale, phase, scatter


def medium(height, density, falloff, pitch, length=3000.):
    # Integrate the two height layers separately along the central camera ray.
    # Assumes no near fade, local fog, surface occluder or shadow.
    slope=math.log(2)*falloff*.001
    t=length*slope*math.sin(math.radians(pitch))
    average=1. if not t else -math.expm1(-t)/t
    return .0005*length*density*math.exp(-height*slope)*average


def envelope(tau, params, angle):
    scale, phase, scatter=params
    transmission=math.exp(-tau*scale)
    return transmission, -math.expm1(-tau*scale)*old.hg(phase,angle)*scatter


def controls():
    for label,h,d,b,e in (("coast",1166.68,.012,.22,24.),("evening",874.81,.009,.2464,9.),
                          ("stand",4534.85,.009,.2464,9.),("edge",2850.,.016,.31,31.)):
        tau=medium(h,d,b,0.)
        for q in (0.,.55,1.):
            params=response(e,d,quality=q)
            t,v=envelope(tau,params,15.)
            ratio=v/envelope(tau,response(e,d,quality=0.),15.)[1]
            print(label,q,"extinction/phase/scatter",*(round(x,4) for x in params),
                  "T30",round(t,5),"direct term / D at 15 degrees",round(ratio,3))


def capture(lines, first, last):
    fields="FIELD SKY SUN FOG AIR_COLUMN LENS CLOUD METER LAYER VIEW".split()
    expected=set(range(first,last+1))
    if not expected or first%24!=1 or last%24!=1:
        raise ValueError("choose inclusive field samples with frame % 24 == 1")
    needed={f for f in expected if f%24==1}
    rows={f:{} for f in needed}
    views={}
    end=stopped=world=0
    for line in lines:
        end+=int("LogExit: Exiting" in line)
        world+=int("UPLANDS digest=845b1ddb " in line)
        stopped+=int("RAD_STOP pending=0" in line)
        if any(x in line for x in ("Fatal error", "Ensure condition failed", "RAD_LIGHT_DROP", "RAD_DROP ")):
            raise ValueError("failed review or incomplete capture")
        hit=re.search(r"\bRAD_([A-Z_]+) f=(\d+) ",line)
        if not hit:
            continue
        tag, f=hit[1],int(hit[2])
        if tag not in fields or f not in expected or (f not in needed and tag!="VIEW"):
            continue
        row=dict(re.findall(r"(\w+)=([^\s]+)",line[hit.end():]))
        if tag=="SUN" and row["index"]!="0":
            continue
        if tag=="VIEW":
            if f in views or row["cut"]!="0" or row["hdr"]!="0" or row["hdrTarget"]!="0":
                raise ValueError(f"unexpected view at {f}")
            views[f]=row
            if f not in needed:
                continue
        if tag in rows[f]:
            raise ValueError(f"multiple {tag} at {f}")
        rows[f][tag]=row
    if not world or stopped!=1 or end!=1 or sorted(views)!=sorted(expected):
        raise ValueError("expected a closed Wildwood review with all views")
    if len({tuple(v[k] for k in ("key","primary","output","secondary","target","aa")) for v in views.values()})!=1:
        raise ValueError("split at raster or view changes")
    for f,r in rows.items():
        if set(r)!=set(fields) or r["AIR_COLUMN"]["id"]!=r["FOG"]["id"] or r["VIEW"]["key"]!=r["METER"]["key"]:
            raise ValueError(f"missing or misbound field at {f}")
        if any(r["FIELD"][k]!="1" for k in ("fogs","clouds")) or r["SKY"]["skies"]!="1":
            raise ValueError("ambiguous sky or fog")
    return rows


def model(r):
    fog,air,sun,field,sky,lens=(r[x] for x in ("FOG","AIR_COLUMN","SUN","FIELD","SKY","LENS"))
    z=float(lens["eye"].split(",")[2])-float(air["originZcm"])
    pitch,yaw=map(float,lens["aim"].split(","))
    def unit(p,y):
        a,b=map(math.radians,(p,y))
        return math.cos(a)*math.cos(b),math.cos(a)*math.sin(b),math.sin(a)
    light=unit(-float(sun["pitch"]),float(sun["yaw"])+180.)
    cosine=sum(a*b for a,b in zip(unit(pitch,yaw),light))
    angle=math.degrees(math.acos(max(-1.,min(1.,cosine))))
    tau=medium(z,float(fog["density"]),float(fog["falloff"]),pitch)
    tau+=medium(z-float(air["offset2Cm"]),float(air["density2"]),float(air["falloff2"]),pitch)
    gates=(fog["enabled"],field["volume"],field["fogShow"],field["volumeShow"],sky["fog"],
           sun["cast"],sun["dynamic"],sun["volumetric"])
    potential=all(x=="1" for x in gates) and float(sun["intensity"])>0 and tau>0
    coeff=float(fog["extinction"]),float(fog["phase"]),float(sun["scatter"])
    t,direct=envelope(tau,coeff,angle)
    if not all(map(math.isfinite,(tau,t,direct,angle,float(r["VIEW"]["exposure"])))):
        raise ValueError("non-finite observation")
    return dict(angle=round(angle,2),configured=potential,scale=coeff,T30=round(t,6),
                unshadowed=round(direct,7) if potential else None,
                near=(fog["volumeStartCm"],air["fadeCm"]),rangeCm=fog["distanceCm"],
                gain=r["VIEW"]["exposure"],strength=sun["strength"],kelvin=sun["kelvin"],
                temperature=sun["temperature"],highlight=lens["highlight"])


def compare(left,right):
    if set(left)!=set(right):
        raise ValueError("different sample frames")
    controls={"LENS":"eye aim local","METER":"method low high up down localShadow",
              "VIEW":"primary secondary output target fov aa evBias format gamut blur overscan",
              "FOG":"density falloff startCm volumeStartCm distanceCm","AIR_COLUMN":"originZcm density2 falloff2 offset2Cm fadeCm",
              "SUN":"pitch yaw intensity disk dynamic cast volumetric extentKm resolution",
              "CLOUD":"baseKm heightKm cover density hasCover hasDensity windward","LAYER":"material",
              "FIELD":"volume grid slices shadow temporal jitter cap","SKY":"sky fog vsm effects shadows post"}
    for f in sorted(left):
        a,b=left[f],right[f]
        for tag,names in controls.items():
            for name in names.split():
                if a[tag][name]!=b[tag][name]:
                    raise ValueError(f"unmatched {tag}.{name} at {f}")
        yield f,a["LENS"]["eye"],model(a),model(b)


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("pair",type=Path,nargs="*")
    cli.add_argument("--first",type=int,default=1321)
    cli.add_argument("--last",type=int,default=1369)
    args=cli.parse_args()
    if not args.pair:
        controls()
    else:
        if len(args.pair)!=2:
            cli.error("supply two closed reviews")
        blocks=[]
        for path in args.pair:
            with path.open(encoding="utf-8-sig",errors="replace") as stream:
                blocks.append(capture(stream,args.first,args.last))
        pairs=list(compare(*blocks))
        row=blocks[0][args.first]
        size=tuple(map(int,row["VIEW"]["primary"].split(",")[2:]))
        v=row["FIELD"]
        dims=grid(size,int(v["grid"]),int(v["slices"])) if v["volume"]=="1" else None
        print("primary",size,"output",row["VIEW"]["output"],"conditional grid",dims)
        print("30m homogeneous height-layer envelope only. Actual occlusion, near fade, shaft contrast and GPU cost unknown.")
        for pair in pairs:
            print(*pair)

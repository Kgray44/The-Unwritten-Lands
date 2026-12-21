"""Pair visible/hidden adult groups at registered Wildwood views. No image or engine writes."""
import argparse
import base64
from collections import defaultdict
import hashlib
import importlib.util
import json
import math
from pathlib import Path
import re
import zlib

import numpy as np

W,H=1600,900
SIZE=W*H//8
STEP=768
FRAME="0,0,1600,900"


def numbers(text,count):
    values=tuple(map(float,text.split(",")))
    if len(values)!=count or not all(map(math.isfinite,values)):
        raise ValueError("invalid vector")
    return np.array(values)


def fields(line):
    pairs=re.findall(r"(\w+)=([^\s]+)",line)
    if len(pairs)!=len(dict(pairs)):
        raise ValueError("duplicate field")
    return dict(pairs)


def index(data):
    rows=defaultdict(list)
    record=re.compile(r"\b(RAD_CANOPY(?:_STATE|_BITS)?|RAD_CROWN_CLOCK|RAD_VIEW|MOTION_CLOTH|RAD_FIELD|RAD_SUN|RAD_FOG|RAD_CLOUD|RAD_SKY) f=(\d+) (.+)")
    for line in data.splitlines():
        if " f=" not in line:
            continue
        m=record.search(line)
        if m:
            rows[m[1],int(m[2])].append(m[3])
    return rows


def one(data,key,f):
    matches=data.get((key,f),())
    if len(matches)!=1:
        raise ValueError(f"missing or duplicate {key} at {f}")
    return fields(matches[0])


def unpack(stamp,parts):
    if int(stamp["bytes"])!=SIZE or int(stamp["pitch"])<W:
        raise ValueError("bad size")
    buf=bytearray()
    for row in parts:
        if row["key"]!=stamp["key"] or int(row["at"])!=len(buf) or len(buf)>=SIZE:
            raise ValueError("wrong view or chunk order")
        chunk=base64.b64decode(row["bits"],validate=True)
        if len(chunk)!=min(STEP,SIZE-len(buf)):
            raise ValueError("bad chunk length")
        buf.extend(chunk)
    if len(buf)!=SIZE or zlib.crc32(buf)!=int(stamp["crc"]):
        raise ValueError("incomplete or changed mask")
    mask=np.unpackbits(np.frombuffer(buf,np.uint8),bitorder="little").reshape(H,W)
    if int(mask.sum())!=int(stamp["hits"]):
        raise ValueError("pixel count mismatch")
    return mask.astype(bool)


def crown_clock(row,stamp,cloth):
    if int(row["moving"])!=11 or int(row["driven"])!=13:
        raise ValueError("incomplete adult material bindings")
    mids=[numbers(slot,2) for slot in row["mids"].split("|")]
    if (len(mids)!=13 or any(slot[0]!=1 for slot in mids) or
            sum(slot[1]>0 for slot in mids)!=11):
        raise ValueError("incomplete adult material signature")
    server,game,epoch=(float(row[k]) for k in ("server","game","epoch"))
    if not (abs(game-float(stamp["sim"]))<.00005 and abs(server-game-epoch)<.00005):
        raise ValueError("wind clock drift")
    fixed=numbers(row["fixed"],2)
    w=numbers(row["wind"],4)
    # Cloth reports cm/s before CrownGain. Wildwood uses m/s after it.
    xy=np.array([float(cloth[k]) for k in ("wx","wy")])*.01
    rest=1-np.linalg.norm(xy)/16.
    gain=1+rest*(1+rest) if .001<=np.linalg.norm(xy)<16 else 1.
    if (not np.allclose(w[:2],xy*gain,rtol=0,atol=.00003) or w[2]!=1 or w[3]!=1 or
            not 0<=float(row["wet"])<=1 or np.any((fixed<0)|(fixed>1))):
        raise ValueError("wrong ordinary CrownGain, weather or gust")
    return tuple(sorted(row.items()))


def read(path,visible,candidate,wind=False,ordinal=False):
    s=Path(path).read_text(errors="replace")
    if ("V4_FAMILY_STATE " in s or s.count("LogExit: Exiting")!=1 or s.count("RAD_STOP pending=0")!=1 or
        re.search(r"Fatal error|Ensure condition failed|RAD_(?:CANOPY_)?DROP |: Error:",s) or
        "UPLANDS digest=845b1ddb " not in s or
        "WILDWOOD_CANOPY parents=8922 snapshot=7a44f0a524e30890 " not in s):
        raise ValueError("unexpected world, incomplete run or dropped view")
    if candidate in (3,4,5,6):
        crossing_route().check_meshes(s,candidate,ordinal)
    if candidate==2 and s.count("WOODLAND_MANTLE active=1 snapshot=7a44f0a524e30890 lists=6")!=1:
        raise ValueError("missing six-group Mantle registration")
    requested=set(re.findall(r"(?i)-CanopyDepthFrames=([0-9+]+)(?=\s|$)",s))
    if len(requested)!=1:
        raise ValueError("one frame schedule required")
    frames=list(map(int,requested.pop().split("+")))
    if not 1<=len(frames)<=16 or any(y-x<8 for x,y in zip(frames,frames[1:])):
        raise ValueError("invalid schedule")
    data=index(s)
    if sorted(f for name,f in data if name=="RAD_CANOPY")!=frames:
        raise ValueError("wrong samples")
    result={}
    for f in frames:
        stamp=one(data,"RAD_CANOPY",f)
        state=one(data,"RAD_CANOPY_STATE",f)
        view=one(data,"RAD_VIEW",f)
        cloth=one(data,"MOTION_CLOTH",f)
        if (stamp["candidate"]!=str(int(candidate)) or state["visible"]!=str(int(visible)) or
            int(state["groups"])!=22 or int(state["rows"])!=8922 or
            stamp["sight"] not in ("0","1") or stamp["rect"]!=FRAME or
            view["primary"]!=FRAME or view["output"]!=FRAME or view["secondary"]!="1600,900" or
            view["target"]!="1600,900" or view["key"]!=stamp["key"] or int(stamp["key"])<=0 or
            view["cut"]!="0" or view["aa"]!="4" or float(view["blur"])!=0 or
            float(view["fov"])!=90 or stamp["jitter"]!=view["jitter"] or
            not math.isclose(float(stamp["dt"]),1/24,abs_tol=.00005) or
            not math.isfinite(float(stamp["sim"]))):
            raise ValueError(f"unregistered station, pose, mask or raster at {f}")
        for key,n in (("eye",3),("aim",3),("jitter",2)):
            numbers(stamp[key],n)
        parts=[fields(v) for v in data.get(("RAD_CANOPY_BITS",f),())]
        mask=unpack(stamp,parts)
        controls={k:stamp[k] for k in "sight sim dt rect eye aim jitter c u v".split()}
        controls.update({k:state[k] for k in ("station","groups","rows")})
        controls.update({k:cloth[k] for k in ("wx","wy","gust","wet")})
        if wind:
            controls["crown"]=crown_clock(one(data,"RAD_CROWN_CLOCK",f),stamp,cloth)
        for tag in ("RAD_FIELD","RAD_SUN","RAD_FOG","RAD_CLOUD","RAD_SKY"):
            for tick in ((f-1)//24*24+1,(f-1)//24*24+25):
                row=one(data,tag,tick)
                controls[(tag,tick)]={k:v for k,v in row.items() if k!="id"}
        sun=controls[("RAD_SUN",(f-1)//24*24+1)]
        controls["source"]=(-float(sun["pitch"]),float(sun["yaw"])+180,float(sun["disk"]))
        result[f]=controls,mask
    return result


def inside(c,u,v,direction,radius):
    # Exact cap test against the four great-circle edges. Pixel counts
    # alone cannot distinguish a tiny clipped crescent from raster rounding.
    for mid,edge in ((c-u,v),(c+u,v),(c-v,u),(c+v,u)):
        norm=np.cross(mid,edge)
        if np.sign(norm@c)*(norm@direction)/np.linalg.norm(norm)<math.sin(radius):
            return False
    return True


def project(stamp):
    c,u,v=(numbers(stamp[k],3) for k in ("c","u","v"))
    centre=c+u*float(stamp["jitter"].split(",")[0])+v*float(stamp["jitter"].split(",")[1])
    scale=np.linalg.norm(centre)
    if not scale>0:
        raise ValueError("degenerate camera")
    axes=np.stack([centre,u,v])/scale
    if not np.allclose(axes@axes.T,np.diag([1,1,(H/W)**2]),rtol=0,atol=2.e-5):
        raise ValueError("projection differs from 90 degree full-frame perspective")
    sight=stamp["sight"]=="1"
    if not sight and not inside(c,u,v,(0,0,1),math.radians(25)):
        raise ValueError("zenith cone clipped or outside view")
    return c,u,v


def report(stamp,on,off):
    c,u,v=project(stamp)
    pitch,yaw,disk=map(math.radians,stamp["source"])
    if not 0<disk<.1 or not all(map(math.isfinite,(pitch,yaw))):
        raise ValueError("invalid sun")
    sun=np.array([math.cos(pitch)*math.cos(yaw),math.cos(pitch)*math.sin(yaw),math.sin(pitch)])
    # dOmega = |det(C,U,V)| dx dy / |C+xU+yV|^3. Integrate at real pixel
    # centres in short strips, including actual subpixel jitter.
    area=abs(c@np.cross(u,v))*4/(W*H)
    x=(np.arange(W)+.5)*2/W-1
    totals=np.zeros((3,6))
    for start in range(0,H,48):
        end=min(H,start+48)
        y=1-(np.arange(start,end)+.5)*2/H
        dx,dy,dz=(c[i]+x[None,:]*u[i]+y[:,None]*v[i] for i in range(3))
        length=np.sqrt(dx*dx+dy*dy+dz*dz)
        weights=area/length**3
        dot=(dx*sun[0]+dy*sun[1]+dz*sun[2])/length
        a,b=on[start:end],off[start:end]
        primary=(dz/length>=math.cos(math.radians(25)) if stamp["sight"]=="0"
                 else np.ones_like(a))
        for t,region in zip(totals,(primary,dot>=math.cos(.5*disk),dot>=math.cos(math.radians(5)))):
            t+=weights[region].sum(),weights[region&~a&~b].sum(),weights[region&a&~b].sum(),\
               weights[region&a&b].sum(),weights[region&~a&b].sum(),np.count_nonzero(region)
    if stamp["sight"]=="0" and not math.isclose(totals[0,0],2*math.pi*(1-math.cos(math.radians(25))),rel_tol=.001):
        raise ValueError("incomplete angular support")
    if totals[:,4].max()>0:
        raise ValueError("hidden-only hit, registration or occlusion mismatch")
    result={}
    for name,(weight,sky,adult,other,_,pixels) in zip(("main","sun","nearSun"),totals):
        if name!="main":
            cone=.5*disk if name=="sun" else math.radians(5)
            # No extrapolation at screen edges. Tiny solar disks have high
            # raster uncertainty even when fully in frame.
            if not inside(c,u,v,sun,cone) or not math.isclose(
                    weight,2*math.pi*(1-math.cos(cone)),rel_tol=.2 if name=="sun" else .002):
                result[name]=None
                continue
        result[name]=dict(sr=weight,sky=sky/weight,adult=adult/weight,other=other/weight,pixels=int(pixels))
    return result


def paired(on,off):
    if not on or on.keys()!=off.keys():
        raise ValueError("station set mismatch")
    rows={}
    for f,(controls,visible) in on.items():
        hidden_controls,hidden=off[f]
        if controls!=hidden_controls:
            raise ValueError(f"registration or lighting mismatch at {f}")
        rows[f]=report(controls,visible,hidden)
    return rows


def review(pairs,archived=False,wind=False):
    # Only split already validated logs. Never search nearby frames, remove
    # a mismatched control or use a different subset for the candidate.
    base=pairs[0][0]
    if not base or any(x.keys()!=base.keys() for pair in pairs for x in pair):
        raise ValueError("station set mismatch")
    for f,(ref,_) in base.items():
        mismatch=set()
        for pair in pairs:
            for run in pair:
                observed=run[f][0]
                mismatch.update(str(k) for k in ref.keys()|observed.keys() if ref.get(k)!=observed.get(k))
        if any(not np.array_equal(off[f][1],pairs[0][1][f][1]) for _,off in pairs[1:]):
            mismatch.add("hidden background")
        label="archive-forward-only" if archived else ("sight" if ref["sight"]=="1" else "zenith25")
        row=dict(f=f,station=ref["station"],mode=label)
        if "stand" in ref and "stand" not in mismatch:
            row["stand"]=ref["stand"]
        if "drift" in ref and "drift" not in mismatch:
            row["drift"]=ref["drift"]
        if wind:
            if "crown" not in ref or archived:
                raise ValueError("a separate forest-wind experiment needs measured crown controls")
            row["hemGust"]=[run[f][0]["gust"] for pair in pairs for run in pair]
            row["hemMatched"]="gust" not in mismatch
            row["scope"]="adult depth only"
            mismatch.discard("gust")
        if mismatch:
            yield dict(row,rejected=sorted(mismatch))
            continue
        try:
            stamp=dict(ref,sight="1") if archived else ref
            values={name:report(stamp,on[f][1],off[f][1])
                    for name,(on,off) in zip(("stock","trial"),pairs)}
            if "light" in ref:
                light=ref["light"]
                if light["view"]=="5" and any(v[k] is None for v in values.values() for k in ("sun","nearSun")):
                    raise ValueError("incomplete sun disk or halo")
                row["light"]=light
            yield dict(row,**values)
        except ValueError as error:
            yield dict(row,rejected=[str(error)])


def crossing_route():
    # Tools/Radiance also has a ForestLight module. Bind the actual launcher.
    file=Path(__file__).resolve().parents[2]/"Tests/Radiance/ForestLight.py"
    spec=importlib.util.spec_from_file_location("ForestLightRoute",file)
    route=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(route)
    return route


def sunlight(data,name,back,views,run):
    """Join the live game-thread light and footing to each submitted sample."""
    emitted=re.findall(r"\[ *(\d+)\]LogTemp: Display: LL_CANOPY_LIGHT (.+)",data)
    if len(emitted)!=15 or data.count("LL_CANOPY_LIGHT ")!=15:
        raise ValueError("incomplete light walk")
    stops={"A":(0,2,4,6,8),"B":range(5),"C":(0,2,4,6,8),"D":(0,1,3,5,9),"Check":(0,2,5,8,10),"West":(0,1,2,3,6),"Bend":range(5)}
    previous={}
    for (prefix,line),(f,n,b,_,_) in zip(emitted,views,strict=True):
        row=fields(line)
        ref=run[f][0]
        if (int(prefix)!=f%1000 or int(row["gt"])!=f or row["stamp"]!="7a44f0a524e30890" or
                int(row["reverse"])!=bool(back) or row["stop"]!=n or int(row["view"])!=b or
                int(row["vertex"])!=stops[name][int(n)]):
            raise ValueError(f"wrong light station at {f}")
        for k,size in (("sole",3),("weather",6),("floor",4),("now",1)):
            numbers(row[k],size)
        pitch,yaw,disk,intensity=numbers(row["sun"],4)
        aim=numbers(ref["aim"],3)[:2]
        if (not 0<pitch<90 or not 0<disk<5 or intensity<=0 or
                np.max(abs(numbers(row["eye"],3)-numbers(ref["eye"],3)))>.006 or
                np.max(abs(numbers(row["aim"],2)-aim))>.001):
            raise ValueError(f"changed light pose at {f}")
        for t in ((f-1)//24*24+1,(f-1)//24*24+25):
            key=ref["RAD_SUN",t]
            delta=np.array([pitch+float(key["pitch"]),(yaw-float(key["yaw"]))%360-180,
                            disk-float(key["disk"]),intensity-float(key["intensity"])])
            if key["index"]!="0" or not np.allclose(delta,0,atol=.0001):
                raise ValueError(f"daylight change at {f}")
        sole=numbers(row["sole"],3)
        if np.linalg.norm(sole-previous.setdefault(n,sole))>.01:
            raise ValueError(f"moved between bearings at {f}")
        if b!=1:
            target=yaw+(180 if b==6 else 0)
            if abs(aim[0]-pitch)>.001 or abs((aim[1]-target+180)%360-180)>.001:
                raise ValueError(f"wrong sun bearing at {f}")
            # Check actual projection too. A correct requested angle alone is insufficient.
            c,u,v=project(ref)
            x,y=map(math.radians,(pitch,target))
            direction=np.array([math.cos(x)*math.cos(y),math.cos(x)*math.sin(y),math.sin(x)])
            centre=c+u*float(ref["jitter"].split(",")[0])+v*float(ref["jitter"].split(",")[1])
            if np.linalg.norm(centre/np.linalg.norm(centre)-direction)>.0001:
                raise ValueError(f"projection misses solar bearing at {f}")
        ref["light"]=row


def stands(data,route,back):
    requested=bool(re.search(r"(?i)(?<!\S)-LivingCanopyRegions(?=\s|$)",data))
    if not requested:
        if "CANOPY_STOP " in data:
            raise ValueError("unexpected stand record")
        return {}
    route.check_regions(data,back)
    rows=[fields(line) for line in re.findall(r"\bCANOPY_STOP (.+)",data)]
    feet=[fields(line) for line in re.findall(r"\bV15_STOP (.+)",data)]
    if len(rows)!=5:
        raise ValueError("incomplete stand census")
    result={}
    for row,stop in zip(rows,feet,strict=True):
        if (any(row[k]!=stop[k] for k in ("digest","survey","stop","vertex","reverse")) or
                not math.hypot(*(float(row[k])-float(stop[k]) for k in ("x","y")))<=.31 or
                row["dated"]!="0" or int(row["class"]) not in range(7) or int(row["soleClass"]) not in range(7)):
            raise ValueError("wrong stand at stop")
        if any(not 0<=float(row[k])<=1 for k in
               "density release ground spruce mature young sapling opening soleDensity".split()):
            raise ValueError("invalid stand weights")
        shares=sum(float(row[k]) for k in ("mature","young","sapling"))
        if shares and abs(shares-1)>.000002:
            raise ValueError("inconsistent age shares")
        result[row["stop"]]=row
    return result


def distribution(rows,trial):
    # Cohorts are fixed from the nominal plot without reading a sky mask.
    # Mature is a separate overlapping proxy. Edge, exposed and opening
    # samples are retained as controls rather than forced into a target.
    zenith=[r for r in rows if r["mode"]=="zenith25"]
    if len(zenith)!=5 or len({r["station"] for r in zenith})!=5 or any("stand" not in r for r in zenith):
        raise ValueError("need five classified upward views")
    groups={"mature":(.7,.9,lambda s: s["class"] in ("0","1","5") and float(s["mature"])>=.65),
            "evergreen":(.8,.95,lambda s:s["class"]=="0"),
            "mixed":(.5,.75,lambda s:s["class"]=="1"),
            "regrowth":(.7,.95,lambda s:s["class"]=="2")}
    result={}
    for label,(low,high,qualifies) in groups.items():
        cohort=[r for r in zenith if qualifies(r["stand"])]
        accepted=[r for r in cohort if "rejected" not in r]
        summary=dict(target=[low,high],scheduled=len(cohort),matched=len(accepted),
                     excluded=[r["station"] for r in cohort if "rejected" in r])
        for key in (("stock","trial") if trial else ("stock",)):
            coverage=[float(r[key]["main"]["adult"]) for r in accepted]
            inside=sum(low<=v<=high for v in coverage)
            summary[key]=dict(closure=coverage,within=inside,
                              percentMatched=100*inside/len(coverage) if coverage else None,
                              percentScheduled=100*inside/len(cohort) if coverage and len(cohort)==len(coverage) else None)
        result[label]=summary
    return result


def drift_control(data):
    off=bool(re.search(r"(?i)(?<!\S)-ZephyrOff(?=\s|$)",data))
    matches=re.findall(r"ZEPHYR_CONTROL budget=(\d+) disabled=(\d+) ",data)
    if matches!=([("0","1")] if off else [("24","0")]):
        raise ValueError("missing or inconsistent airborne debris control")
    return "disabled" if off else "ordinary"


def crossing(path,visible,candidate,wind=False,ordinal=False):
    """Bind submitted depth to the crossing, independent of the Golden trail labels."""
    data=Path(path).read_text(errors="replace")
    route=crossing_route()
    [(name,back)]=re.findall(r'CSVEvent "Cmd: Genesis.BookRoute V15Canopy(Bend|West|Check|[ABCD])(Reverse)?" ',data)
    solar=bool(re.search(r"(?i)(?<!\S)-CanopyWalkLight(?=\s|$)",data))
    if solar!=("LL_CANOPY_LIGHT " in data):
        raise ValueError("unconfirmed sunlight walk")
    route.check_crossing(data,name,bool(back),False,candidate,solar,ordinal)
    plots=stands(data,route,bool(back))
    drift=drift_control(data) if wind or "-zephyroff" in data.lower() else None
    if drift=="disabled" and not wind:
        raise ValueError("particle-free controls require the crown clock")
    views=route.sampled_views(data,solar)
    frames=[v[0] for v in views]
    route.check_upward(data,frames,not visible,candidate,solar)
    run=read(path,visible,candidate,wind,ordinal)
    if list(run)!=frames:
        raise ValueError("Unexpected depth schedule")
    if solar:
        sunlight(data,name,back,views,run)
    for f,n,b,_,_ in views:
        ref=run[f][0]
        if ref["sight"]!="1":
            raise ValueError("Expected unmodified crossing camera")
        if plots:
            ref["stand"]=plots[n]
        if drift:
            ref["drift"]=drift
        ref["station"]=name+back+n+{1:"",5:"-toward",6:"-away"}[b]
        if b==1:
            if abs(numbers(ref["aim"],3)[0]-88)>.001:
                raise ValueError("Expected the ordinary 88 degree upward view")
            ref["sight"]="0"
        project(ref)
    return run


def visible_sky(path,trial):
    # Reusing the same mask for both arguments counts all scene hits as
    # retained. No inference of tree ownership from a visible-only capture.
    for f,(stamp,mask) in crossing(path,True,trial).items():
        cap=report(stamp,mask,mask)["main"]
        yield dict(f=f,station=stamp["station"],pixels=cap["pixels"],sky=cap["sky"])


def archive(paths):
    # Only these exact two mistaken forward captures may be reinterpreted.
    fingerprints=("9b32cbf2a4216ac08fed0bac0668e0707364b7bafb6ddd2328651d83308a9b46",
                  "96b2bce43dd80d71aea3a9189bf8874499a23bcb05990ffbb522b37cea937da5")
    if tuple(hashlib.sha256(Path(p).read_bytes()).hexdigest() for p in paths)!=fingerprints:
        raise ValueError("expected original 168Up and 168Bare only")


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("visible")
    cli.add_argument("hidden",nargs="?")
    cli.add_argument("--sky-only",choices=["stock","living"],help="Single visible crossing. No adult attribution.")
    trees=cli.add_mutually_exclusive_group()
    trees.add_argument("--shoulder",action="store_true",help="Original vs Shoulder")
    trees.add_argument("--shoulder-sugar",action="store_true",help="SugarLift vs SugarLift plus Shoulder")
    trees.add_argument("--ordinal-maple",action="store_true",help="Check Palmate vs original-ordinal material at identical membership")
    trees.add_argument("--palmate",action="store_true",help="Compare A107 controls against A109 low shoots")
    trees.add_argument("--sugar",action="store_true",help="Require slope maple only, holding spruce fixed")
    trees.add_argument("--mantle",action="store_true",help="Require the separate six-group A106 trial")
    cli.add_argument("--trial",nargs=2,metavar=("VISIBLE","HIDDEN"))
    cli.add_argument("--per-frame",action="store_true")
    cli.add_argument("--crown-clock",action="store_true",help="Require measured crown wind on both arms")
    cli.add_argument("--archive-forward",action="store_true")
    cli.add_argument("--crossing",action="store_true",help="Measure the five walking panorama zenith caps")
    cli.add_argument("--distribution",action="store_true",help="Report coverage by registered stand with --regions captures")
    cli.add_argument("--gaps",action="store_true",help="Separate closed and reopened zenith rays and measure 17 and 65 pixel clear regions")
    args=cli.parse_args()
    if args.ordinal_maple and not (args.crossing and args.trial and args.per_frame and args.crown_clock):
        cli.error("--ordinal-maple requires --crossing --trial --per-frame --crown-clock")
    if args.gaps and not (args.crossing and args.trial and args.per_frame and not args.sky_only):
        cli.error("--gaps requires a paired crossing with --trial and --per-frame")
    if args.distribution and (not args.crossing or not args.per_frame or args.sky_only):
        cli.error("distribution requires --crossing --per-frame and paired masks")
    if (args.mantle or args.sugar or args.palmate or args.shoulder or args.shoulder_sugar) and not (args.trial and args.per_frame and args.crown_clock):
        cli.error("New canopy comparisons need --trial with both controls, --per-frame and --crown-clock")
    if args.sky_only:
        if args.trial or args.hidden or args.archive_forward or not args.crossing:
            cli.error("sky-only requires one visible crossing")
        for row in visible_sky(args.visible,args.sky_only=="living"):
            print(json.dumps(row,allow_nan=False))
        raise SystemExit(0)
    if not args.hidden:
        cli.error("hidden control required")
    if args.crossing and (not args.per_frame or args.archive_forward):
        cli.error("crossing requires --per-frame and a fresh panorama")
    if args.crown_clock and (not args.per_frame or args.archive_forward):
        cli.error("--crown-clock needs --per-frame and a new native capture")
    if args.archive_forward:
        if args.trial or not args.per_frame:
            cli.error("use --archive-forward only with --per-frame on 168Up and 168Bare")
        archive((args.visible,args.hidden))
    if args.per_frame:
        load=crossing if args.crossing else read
        treatments=((3,6) if args.shoulder_sugar else (0,5) if args.shoulder else
                    (3,4) if args.palmate else (0,3 if args.sugar else 2 if args.mantle else 1))
        if args.ordinal_maple:
            treatments=(4,4)
            route=crossing_route()
            registrations=[route.maple_rows(Path(p).read_text(errors="replace"),i>=2)
                           for i,p in enumerate((args.visible,args.hidden,*args.trial))]
            if any(rows!=registrations[0] for rows in registrations[1:]):
                raise ValueError("ordinal groups changed membership, bounds or geometry")
        pairs=[(load(a,True,treatments[i],args.crown_clock,args.ordinal_maple and i==1),
                load(b,False,treatments[i],args.crown_clock,args.ordinal_maple and i==1)) for i,(a,b) in
               enumerate([(args.visible,args.hidden)]+([args.trial] if args.trial else []))]
        count=0
        if args.gaps:
            import CrownGaps
            rows=list(CrownGaps.review(pairs,args.crown_clock))
        else:
            rows=list(review(pairs,args.archive_forward,args.crown_clock))
        labels={"models":{"stock":"SugarLift","trial":"Palmate"}} if args.palmate else {}
        if args.ordinal_maple:
            labels={"models":{"stock":"Palmate","trial":"OrdinalMaple"}}
            for row in rows:
                f=row["f"]
                changed=int(np.count_nonzero(pairs[0][0][f][1]!=pairs[1][0][f][1]))
                row["changedPrimaryPixels"]=changed
                if changed:
                    row.setdefault("rejected",[]).append("changed visible mask")
        if args.shoulder or args.shoulder_sugar:
            labels={"models":{"stock":"SugarLift" if args.shoulder_sugar else "Original",
                              "trial":"SugarLift + Shoulder" if args.shoulder_sugar else "Shoulder"}}
        for row in rows:
            print(json.dumps(dict(row,**labels),allow_nan=False))
            count+=int("rejected" not in row)
        if args.distribution:
            print(json.dumps(dict(groups=distribution(rows,args.trial),**labels),allow_nan=False))
        if not count:
            raise SystemExit("no accepted frames")
        if count!=len(pairs[0][0]):
            raise SystemExit(2)
        raise SystemExit(0)
    reference=None
    for trial,paths in enumerate(((args.visible,args.hidden),args.trial)):
        if not paths:
            continue
        on,off=(read(path,shown,trial) for shown,path in zip((True,False),paths))
        if trial and (on.keys()!=reference.keys() or any(on[f][0]!=reference[f][0] or
                not np.array_equal(off[f][1],hidden_base[f][1]) for f in on)):
            raise ValueError("stock and trial differ in pose, controls or background")
        for f,r in paired(on,off).items():
            print("trial" if trial else "stock",f,on[f][0]["station"],
                  "sight" if on[f][0]["sight"]=="1" else "zenith25",r)
        reference,hidden_base=on,off

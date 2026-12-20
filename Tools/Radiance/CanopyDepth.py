"""Pair visible/hidden adult groups at registered Wildwood views. No image or engine writes."""
import argparse
import base64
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


def one(data,key,f):
    matches=re.findall(r"\b"+key+r" f="+str(f)+r" ([^\r\n]+)",data)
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


def read(path,visible,candidate):
    s=Path(path).read_text(errors="replace")
    if (s.count("LogExit: Exiting")!=1 or s.count("RAD_STOP pending=0")!=1 or
        re.search(r"Fatal error|Ensure condition failed|RAD_(?:CANOPY_)?DROP |: Error:",s) or
        "UPLANDS digest=845b1ddb " not in s or
        "WILDWOOD_CANOPY parents=8922 snapshot=7a44f0a524e30890 " not in s):
        raise ValueError("unexpected world, incomplete run or dropped view")
    requested=set(re.findall(r"(?i)-CanopyDepthFrames=([0-9+]+)(?=\s|$)",s))
    if len(requested)!=1:
        raise ValueError("one frame schedule required")
    frames=list(map(int,requested.pop().split("+")))
    if not 1<=len(frames)<=16 or any(y-x<8 for x,y in zip(frames,frames[1:])):
        raise ValueError("invalid schedule")
    if sorted(map(int,re.findall(r"\bRAD_CANOPY f=(\d+)",s)))!=frames:
        raise ValueError("wrong samples")
    result={}
    for f in frames:
        stamp=one(s,"RAD_CANOPY",f)
        state=one(s,"RAD_CANOPY_STATE",f)
        view=one(s,"RAD_VIEW",f)
        cloth=one(s,"MOTION_CLOTH",f)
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
        parts=[fields(v) for v in re.findall(r"\bRAD_CANOPY_BITS f="+str(f)+r" ([^\r\n]+)",s)]
        mask=unpack(stamp,parts)
        controls={k:stamp[k] for k in "sight sim dt rect eye aim jitter c u v".split()}
        controls.update({k:state[k] for k in ("station","groups","rows")})
        controls.update({k:cloth[k] for k in ("wx","wy","gust","wet")})
        for tag in ("RAD_FIELD","RAD_SUN","RAD_FOG","RAD_CLOUD","RAD_SKY"):
            for tick in ((f-1)//24*24+1,(f-1)//24*24+25):
                row=one(s,tag,tick)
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
    totals=np.zeros((3,5))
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
               weights[region&a&b].sum(),weights[region&~a&b].sum()
    if stamp["sight"]=="0" and not math.isclose(totals[0,0],2*math.pi*(1-math.cos(math.radians(25))),rel_tol=.001):
        raise ValueError("incomplete angular support")
    if totals[:,4].max()>0:
        raise ValueError("hidden-only hit, registration or occlusion mismatch")
    result={}
    for name,(weight,sky,adult,other,_) in zip(("main","sun","nearSun"),totals):
        if name!="main":
            cone=.5*disk if name=="sun" else math.radians(5)
            # No extrapolation at screen edges. Tiny solar disks have high
            # raster uncertainty even when fully in frame.
            if not inside(c,u,v,sun,cone) or not math.isclose(
                    weight,2*math.pi*(1-math.cos(cone)),rel_tol=.2 if name=="sun" else .002):
                result[name]=None
                continue
        result[name]=dict(sr=weight,sky=sky/weight,adult=adult/weight,other=other/weight)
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


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("visible")
    cli.add_argument("hidden")
    cli.add_argument("--trial",nargs=2,metavar=("VISIBLE","HIDDEN"))
    args=cli.parse_args()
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

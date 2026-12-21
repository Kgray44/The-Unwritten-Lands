"""Read existing BookRoute SDR PNG sequences. Never starts UE or writes images.

Frame coordinates use pixel centres. A screen region is not a tracked vertex.
Wall submit and backbuffer timestamps are distinct from world and playback time.
"""
import argparse
import csv
from itertools import groupby
import math
from pathlib import Path
import re
import sys

import numpy as np
from PIL import Image

import CaptureBlur
import Motion

# CSV frame numbers. Same 4.30 m/s walk, two matched simulation rates.
WINDOWS={24:((943,972),(1082,1105),(1213,1232)),60:((952,1005),(1279,1338),(1607,1654))}
INPUT={24:(951,1002,1218),60:(951,1079,1619)}
SITES={"walk":{"Grass":(571,732),"Bough":(502,285),"Opening":(745,345)},
       "stop":{"Grass":(1132,751),"Bough":(602,178),"Opening":(499,428)}}


def events(rate):
    start,switch,end=INPUT[rate]
    # Append to the existing menu path through 528. UE's CSV parser keeps
    # an ordered array per tick. Keep Shot after an input on the same tick.
    commands=[(start,"Input.+key W"),(switch,"Input.+key V"),
              (switch+1,"Input.-key V"),(end,"Input.-key W")]
    commands.extend((i,"Shot") for lo,hi in WINDOWS[rate] for i in range(lo,hi+1))
    return ",".join(f"{i}:{cmd}" for i,cmd in sorted(commands,key=lambda item:item[0]))


def runs(captures):
    for _,group in groupby(enumerate(captures),lambda item:item[1]-item[0]):
        yield [frame for _,frame in group]


def projected(ref,view):
    x,y,w,h=Motion.numbers(view["primary"],4)
    _,_,outw,outh=Motion.numbers(view["output"],4)
    j,k=Motion.numbers(view["jitter"],2)
    u,v=(ref[0]+.5)/1600,(ref[1]+.5)/900
    return (math.floor(x+(u+.5*j)*w),math.floor(y+(v-.5*k)*h)),(u*outw,v*outh)


def hem(point,view):
    x,y,w,h=Motion.numbers(view["primary"],4)
    _,_,outw,outh=Motion.numbers(view["output"],4)
    u,v=Motion.numbers(point["xy"],2)
    return tuple(map(math.floor,Motion.numbers(point["raster"],2))),((u-x)*outw/w,(v-y)*outh/h)


def velocity(row,view):
    if not row:
        return None,None,None
    cells=row["patch"].split("|")
    if len(cells)!=9:
        raise ValueError("expected 3 by 3 sample")
    x,y,z=Motion.numbers(cells[4],3)
    if z<=0:
        return None,None,None
    delta=Motion.decode(x,y,*Motion.numbers(view["output"],4)[2:])
    return (z,None,None) if delta is None else (z,*delta)


def metrics(rgb):
    if min(rgb.shape[:2])<10:
        raise ValueError("region outside frame")
    y=rgb@np.array([.2126,.7152,.0722],np.float32)
    dx=abs(y[1:,1:]-y[1:,:-1])
    dy=abs(y[1:,1:]-y[:-1,1:])
    return tuple(round(float(x),4) for x in (np.median(y),np.ptp(np.percentile(y,[10,90])),
                                              np.percentile(np.hypot(dx,dy),90)))


def ticks(s,name):
    for match in re.finditer(r"\b"+name+r" f=(\d+) ([^\r\n]+)",s):
        yield int(match[1]),dict(re.findall(r"(\w+)=([^\s]+)",match[2]))


class Sequence:
    def __init__(self,root,key,rate,native=True):
        if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_-]+",key):
            raise ValueError("unsafe key")
        self.rate=rate
        self.key=key
        self.folder=root/"Tests"/("BookRoute-"+key)/"Saved/Screenshots/WindowsEditor"
        s=(root/"Evidence"/(key+".log")).read_text(errors="replace")
        if ("UPLANDS digest=845b1ddb " not in s or "WILDWOOD_CANOPY parents=8922 snapshot=7a44f0a524e30890 " not in s
            or not re.search(r"(?i)-fps="+str(rate)+r"(?=\s|$)",s) or "-Deterministic" not in s):
            raise ValueError("wrong clock or world")
        for t,cmd in zip(INPUT[rate],("Input.+key W","Input.+key V","Input.-key W")):
            if s.count(f'CsvExecCommand : {cmd}" [Frame {t}]')!=1:
                raise ValueError("wrong walk schedule "+cmd)
        c,h,v,b=CaptureBlur.audit(s)
        self.shots,self.host,self.view,self.buffer=c,h,v,b
        if len(c)>256 or len(list(self.folder.glob("ScreenShot*.png")))!=len(c):
            raise ValueError("unexpected batch size")
        self.clock=CaptureBlur.rows(s,"RAD_CRYSTAL",min(c),max(c)) if "RAD_CRYSTAL " in s else {}
        _,self.points,self.gpu,_,_=Motion.parse(s.splitlines())
        self.sites={}
        for f,r in ticks(s,"RAD_SITE"):
            if f not in c:
                continue
            at=(f,int(r["key"]),r["tag"])
            if at in self.sites:
                raise ValueError("duplicate probe")
            self.sites[at]=r
        self.wind={f:(r["wx"],r["wy"],r["gust"],r["wet"]) for f,r in ticks(s,"MOTION_CLOTH") if f in v}
        self.weather={name:[(f,tuple(sorted((k,val) for k,val in r.items() if k!="id")))
                            for f,r in ticks(s,name) if min(c)-24<=f<=max(c)+24]
                      for name in ("RAD_SUN","RAD_FOG","RAD_CLOUD","RAD_LENS","RAD_METER")}
        if not all(self.weather.values()):
            raise ValueError("missing weather or camera")
        stamp=None
        configs=set()
        for f in range(min(c),max(c)+1):
            view=v[f]
            cfg=Motion.configuration(view,b[f])
            if (view["hdr"]!="0" or view["hdrTarget"]!="0" or float(view["blur"])!=0 or
                view["output"]!="0,0,1600,900" or view["secondary"]!="1600,900" or
                view["target"]!="1600,900" or float(view["overscan"])!=1 or float(view["crop"])!=1 or
                (native and not cfg["equal_pixels"])):
                raise ValueError(f"unexpected raster or blur at {f}")
            configs.add(tuple(view[k] for k in "primary output aa historyPct historySamples".split()))
            if self.clock:
                r=self.clock[f]
                now=float(r["sim"])
                if (r["key"]!=view["key"] or float(r["dyn"])!=0 or not math.isfinite(now)
                    or not abs(float(r["dt"])-1/rate)<.00005 or
                    (stamp is not None and abs(now-stamp-1/rate)>.00005)):
                    raise ValueError(f"sim step, dynamic setting or view differs at {f}")
                stamp=now
        if len(configs)!=1:
            raise ValueError("changing raster or AA")
        self.config=configs.pop()

    def report(self):
        for seq in runs(self.shots):
            t=[float(self.buffer[f]["time"]) for f in seq]
            if len(t)>1 and (not np.isfinite(t).all() or min(np.diff(t))<=0):
                raise ValueError("ambiguous backbuffer order")
            wall=round((len(t)-1)/(t[-1]-t[0]),2) if len(t)>1 else None
            print(self.key,seq[0],seq[-1],len(seq),"simulation Hz" if self.clock else "requested Hz only",
                  self.rate,"wall backbuffers/s",wall,"raster/AA",*self.config,file=sys.stderr)

    def frames(self, inspect=None):
        for seq in runs(self.shots):
            prev=None
            for index,f in enumerate(seq):
                n,w,h=self.shots[f]
                view,host=self.view[f],self.host[f]
                if view["cut"]!="0" and index:
                    raise ValueError(f"cut within clip at {f}")
                key=int(view["key"])
                with Image.open(self.folder/f"ScreenShot{n:05d}.png") as im:
                    if im.format!="PNG" or im.size!=(w,h) or im.mode not in ("RGB","RGBA"):
                        raise ValueError("wrong delivered image")
                    rgb=np.asarray(im)[:,:,:3]
                if inspect is not None:
                    inspect(f,rgb)
                dt=(float(self.buffer[f]["time"])-prev) if prev is not None else None
                prev=float(self.buffer[f]["time"])
                clock=self.clock.get(f,{})
                common=(self.key,n,f,seq[0],round(index/self.rate,8),clock.get("sim"),clock.get("dt"),
                        view["time"],self.buffer[f]["time"],dt,host["first"],host["vx"],view["primary"],
                        view["aa"],view["jitter"],view["exposure"],clock.get("clamp"),clock.get("weight"))
                sites={}
                if host["first"]=="0":
                    for (t,k,tag),p in self.points.items():
                        if t==f and k==key and tag.startswith(("HemRight_","HemInner_","Hem_")):
                            sites[tag]=(*hem(p,view),p)
                else:
                    phase="walk" if f<(INPUT[self.rate][2]-(60 if self.rate==60 else 24)) else "stop"
                    for tag,ref in SITES[phase].items():
                        sites[tag]=(*projected(ref,view),{})
                if not sites:
                    raise ValueError(f"no subject at {f}")
                for tag,(pre,post,p) in sites.items():
                    at=f,key,tag
                    site=self.sites.get(at)
                    if site and tuple(map(int,site["pre"].split(",")))!=pre:
                        raise ValueError("logged jitter differs")
                    if (p or site) and at not in self.gpu:
                        raise ValueError("missing submitted GPU read")
                    if self.clock and not p and not site and any(lo<f<=hi+1 for lo,hi in WINDOWS[self.rate][1:]):
                        raise ValueError("missing GPU site")
                    x,y=map(math.floor,post)
                    if not 24<=x<w-24 or not 24<=y<h-24:
                        raise ValueError("window clipped")
                    metric=metrics(rgb[y-24:y+25,x-24:x+25])
                    yield (*common,tag,*pre,*post,*velocity(self.gpu.get(at),view),p.get("uvBound"),
                           p.get("pair"),p.get("full"),p.get("rigid"),*metric)


COLUMNS="run png frame segment playback_s world_s delta_s submit_s buffer_s wall_delta_s first speedX primary aa jitter exposure clamp fog tag preX preY outX outY depth_cm gpuX gpuY bound pair full rigid Y range80 edge90".split()

def paired(a,b,axis):
    if a.shots!=b.shots or a.rate!=b.rate or a.weather!=b.weather or a.wind!=b.wind:
        raise ValueError("different captures, clock, lens, weather or cloth inputs")
    if not a.clock or not b.clock:
        raise ValueError("need actual Crystal clocks on both arms")
    if axis not in ("tsr","fog","aa","scale"):
        raise ValueError("unknown comparison")
    change={"tsr":"clamp","fog":"weight","aa":"aa","scale":"primary"}[axis]
    for f in a.clock:
        for left,right,fields in (
            (a.host,b.host,"first view vx vy yaw saved reduced requested"),
            (a.view,b.view,"primary secondary output aa fov cut evBias focus dofShow dofQuality blur historyPct historySamples"),
            (a.clock,b.clock,"sim dt eye aim clamp speed flicker resurrect thin quality fog weight dyn")):
            for key in fields.split():
                x,y=left[f][key],right[f][key]
                if key==change:
                    if x==y:
                        raise ValueError(f"no intervention at {f}")
                elif x!=y:
                    raise ValueError(f"unmatched {key} at {f}")
    print("Matched available route and view controls. Check actual wind, coverage and object identity separately.",file=sys.stderr)


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("rate",type=int,choices=INPUT)
    p.add_argument("key",nargs="?")
    p.add_argument("--root",type=Path,default=Path("D:/UnwrittenLands"))
    p.add_argument("--compare")
    p.add_argument("--axis",choices=("tsr","fog","aa","scale"),default="tsr")
    p.add_argument("--allow-scaled",action="store_true")
    a=p.parse_args()
    if not a.key:
        print(events(a.rate))
    else:
        base=Sequence(a.root,a.key,a.rate,not a.allow_scaled)
        clips=[base]
        if a.compare:
            other=Sequence(a.root,a.compare,a.rate,not (a.allow_scaled or a.axis=="scale"))
            paired(base,other,a.axis)
            clips.append(other)
        writer=csv.writer(sys.stdout,lineterminator="\n")
        writer.writerow(COLUMNS)
        for clip in clips:
            clip.report()
            writer.writerows(clip.frames())

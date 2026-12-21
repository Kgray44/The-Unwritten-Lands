"""Bounded isolated image comparisons. No launch, user preference or global writes."""
import argparse
from dataclasses import dataclass
from pathlib import Path
import re

import CrystalWalk as cw
from Motion import numbers


@dataclass(frozen=True)
class Mode:
    scale:int=100
    aa:int=4
    clamp:int=4
    weight:float=.9

    def axis(self):
        if self.scale!=100:
            return "scale"
        if self.aa!=4:
            return "aa"
        if self.clamp!=4:
            return "tsr"
        if self.weight!=.9:
            return "fog"
        return None


# Keep all existing Core command strings and their priorities intact.
MODES={"native":Mode(),"auto":Mode(0),"tsr":Mode(clamp=2),"fog":Mode(weight=.7),
       "off":Mode(aa=0),"fxaa":Mode(aa=1),"taa":Mode(aa=2),
       "75":Mode(75),"85":Mode(85),"150":Mode(150)}


def settings(key):
    m=MODES[key]
    args=["DisableAllScreenMessages","r.DynamicRes.OperationMode 0",
          "r.SecondaryScreenPercentage.GameViewport 100","r.DepthOfFieldQuality 0"]
    if m.scale:
        args.append(f"r.ScreenPercentage {m.scale}")
    if m.aa!=4:
        args.append(f"r.AntiAliasingMethod {m.aa}")
    if m.clamp!=4:
        args.append(f"r.TSR.Velocity.WeightClampingSampleCount {m.clamp}")
    if m.weight!=.9:
        args.append(f"r.VolumetricFog.HistoryWeight {m.weight:.2f}")
    return args+["CsvProfile FRAMES=1800"]


def verify(clip,key,log):
    m=MODES[key]
    expected={",".join(settings(key))}
    if set(re.findall(r'-ExecCmds="([^"]+)"',log))!=expected:
        raise ValueError("different settings requested")
    for flag in ("-RadianceCrystal","-O11MotionSplit","-RadianceCapeVelocity",
                 "-RadianceCapeMaterial=/Game/UnwrittenLands/Radiance/M_CapeMotion.M_CapeMotion"):
        if not re.search(r'(?<!\S)'+re.escape(flag)+r'(?!\S)',log):
            raise ValueError("missing diagnostic control "+flag)
    if list(clip.shots)!=[k+1 for a,b in cw.WINDOWS[60] for k in range(a,b+1)] or clip.rate!=60:
        raise ValueError("require the contiguous walking schedule")
    if set(clip.clock)!=set(range(953,1656)):
        raise ValueError("missing clocks")
    jitter=False
    for f,r in clip.clock.items():
        view=clip.view[f]
        left,top,w,h=numbers(view["primary"],4)
        if left or top or min(w,h)<=0 or abs(w/h-16/9)>.003:
            raise ValueError("primary crop or aspect change")
        if m.scale and (w,h)!=(16*m.scale,9*m.scale):
            raise ValueError(f"requested {m.scale}% but measured {w}x{h}")
        if (int(view["aa"])!=m.aa or float(view["dofQuality"])!=0 or float(view["blur"])!=0
            or view["cut"]!="0" or float(view["historyPct"])!=200 or float(view["historySamples"])!=16
            or float(view["dpi"])!=1 or float(view["scale"])!=1 or view["mode"]!="2" or
            any(float(r[k])!=x for k,x in (("dyn",0),("speed",1),("fog",1),("clamp",m.clamp),("weight",m.weight)))):
            raise ValueError(f"unexpected settings at {f}")
        jitter|=any(numbers(view["jitter"],2))
    if jitter!=(m.aa in (2,4)):
        raise ValueError("unexpected temporal jitter")
    return int(w),int(h)


def load(root,run,key):
    clip=cw.Sequence(root,run,60,MODES[key].scale==100)
    actual=verify(clip,key,(root/"Evidence"/(run+".log")).read_text(errors="replace"))
    print(run,key,"actual primary",*actual,"output",clip.config[1],"AA",clip.config[2])
    return clip


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("mode",choices=MODES)
    p.add_argument("run",nargs="?")
    p.add_argument("--root",type=Path,default=Path("D:/UnwrittenLands"))
    p.add_argument("--native",default="ForestLight168Native")
    a=p.parse_args()
    if not a.run:
        print(",".join(settings(a.mode)))
    else:
        other=load(a.root,a.run,a.mode)
        axis=MODES[a.mode].axis()
        if axis:
            import CrystalDetail as cd
            native=load(a.root,a.native,"native")
            cd.compare(native,other,axis)
            cd.report([native,other])

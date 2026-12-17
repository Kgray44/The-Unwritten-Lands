"""Compare fixed-lens rock and ford images near independently projected fleck paths."""
from collections import defaultdict
from pathlib import Path
import math
import re
import sys

import numpy as np
from PIL import Image
from FoamReview import tracks

PROJECTION=("width","height","cx","cy","rx","ry","ux","uy")


def calibrated(eye):
    measured=any(k in eye for k in PROJECTION)
    if not all(math.isfinite(v) for v in eye.values()) or not 0.<eye["fov"]<180.:
        raise ValueError("Nonfinite or invalid lens")
    if measured:
        if not all(k in eye for k in PROJECTION):
            raise ValueError("Incomplete projection")
        if eye["rx"]*eye["uy"]-eye["ry"]*eye["ux"]>=-1.:
            raise ValueError("Invalid projection basis")
    return measured


def images(log):
    view=None
    for line in log.splitlines():
        if "GENESIS_FOAM_VIEW " in line:
            action,*row=line.split("GENESIS_FOAM_VIEW ")[1].split()
            view={k:float(v) for k,v in (item.split("=") for item in row)}
        m=re.search(r'Tracing Screenshot "(ScreenShot[0-9]+)"',line)
        if m and view:
            if not calibrated(view) and "-FleckProjection" in log:
                raise ValueError("Expected native projection")
            yield action,view,m[1]
            view=None


def project(eye,xyz,w,h):
    x,y,z=(v-eye[k] for k,v in zip("xyz",xyz))
    p,a=map(math.radians,(eye["pitch"],eye["yaw"]))
    along=x*math.cos(a)+y*math.sin(a)
    across=y*math.cos(a)-x*math.sin(a)
    depth=along*math.cos(p)+z*math.sin(p)
    if depth<40.:
        return None
    up=z*math.cos(p)-along*math.sin(p)
    if calibrated(eye):
        if (eye["width"],eye["height"])!=(w,h):
            raise ValueError("Viewport and screenshot sizes disagree")
        return (round(eye["cx"]+(across*eye["rx"]+up*eye["ux"])/depth),
                round(eye["cy"]+(across*eye["ry"]+up*eye["uy"])/depth))
    # Historical fixed-lens runs predate native calibration.
    if (w,h)!=(1628,1062):
        raise ValueError("Uncalibrated viewport")
    scale=h*(16/9)*.5/math.tan(math.radians(eye["fov"])*.5)/depth
    return round(w*.5+scale*across),round(h*.5-scale*up)


def compare(control,trial,root):
    observed=defaultdict(list)
    paths=tracks(trial)
    off,on=list(images(control)),list(images(trial))
    legs="GENESIS_LEG_CONTROL PASS" in control
    if legs:
        ambient=tracks(control)
        if not ambient or any(k>=2**31 or paths.get(k,[])[:len(s)]!=s for k,s in ambient.items()):
            raise ValueError("Ambient trajectories differ in leg control")
        paths={k:v for k,v in paths.items() if k>=2**31}
    if len(off)!=10 or len(on)!=14 or (not legs and "GENESIS_FOAM_CONTROL PASS" not in control):
        raise ValueError("Need the short disabled route and complete enabled route")
    for (action,a,ref),(event,b,test) in zip(off,on):
        if a.get("hidden",0)!=int(legs) or b.get("hidden",0)!=0:
            raise ValueError("Unmatched leg control")
        if calibrated(a)!=calibrated(b) or (calibrated(a) and any(abs(a[k]-b[k])>.01 for k in PROJECTION)):
            raise ValueError("Unmatched projection")
        if action!=event or a["control"]!=int(not legs) or b["control"]!=0. or any(
                abs(a[k]-b[k])>.001 for k in ("t","x","y","z","pitch","yaw","fov")):
            raise ValueError("Unmatched lens")
        if action=="turn":
            continue
        def light(name):
            with Image.open(root/(name+".png")) as im:
                return np.asarray(im.convert("L"),dtype=np.int16)
        candidate,reference=light(test),light(ref)
        if candidate.shape!=reference.shape:
            raise ValueError("Unmatched image sizes")
        delta=candidate-reference
        h,w=delta.shape
        for ident,series in paths.items():
            for low,high in zip(series,series[1:]):
                if not low[0]<=b["t"]<high[0] or high[0]-low[0]>.28 or min(low[-1],high[-1])<.4:
                    continue
                weight=(b["t"]-low[0])/(high[0]-low[0])
                point=[x+(y-x)*weight for x,y in zip(low[2:5],high[2:5])]
                pixel=project(b,point,w,h)
                if pixel is None:
                    continue
                x,y=pixel
                if not (32<=x<w-32 and 32<=y<h-32):
                    continue
                center=delta[y-10:y+11,x-10:x+11]
                outer=delta[y-30:y+31,x-30:x+31]
                # Reject a bright patch already common throughout this neighbourhood.
                score=float(np.percentile(center,93)-np.percentile(outer,90))
                # A shifted silhouette both brightens and darkens nearby
                # pixels. Require strong positive support with little loss.
                bright=int(np.count_nonzero(center>40))
                dark=int(np.count_nonzero(center< -40))
                if score>10 and bright>=12 and dark*4<bright:
                    observed[action,ident].append((test,x,y,round(score,1)))
    confirmed=set()
    for (action,ident),hits in observed.items():
        if len(hits)>=2 and math.dist(hits[0][1:3],hits[-1][1:3])>8:
            print(action,ident,hits)
            confirmed.add(action)
    if legs:
        if not {"idle","side"}<=confirmed:
            raise ValueError("Need moving leg highlights in the overhead and side views")
    elif not {"rock","idle"}<=confirmed:
        raise ValueError("Need a moving highlight in both the rock and overhead views")


if __name__=="__main__":
    compare(*(Path(p).read_text(errors="replace") for p in sys.argv[1:3]),Path("Saved/Screenshots/WindowsEditor"))

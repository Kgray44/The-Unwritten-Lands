"""Standalone cutter checks. Pass the Character directory after applying the patch.
Optional UE evidence uses the private -ExplorerCutterProbe review and --log.
These geometry and timing checks use the actual section coordinates. They do
not verify the loaded skeleton, collisions with Wren, or rendered occlusion.
"""
import argparse
import math
import re
from pathlib import Path


def check(ok, details):
    if not ok:
        raise ValueError(details)


def geometry(folder):
    art = (folder / "ExplorerCutterArt.h").read_text()
    code = (folder / "ExplorerCutter.cpp").read_text()
    angle = float(re.search(r"OpenDegrees=([0-9.]+)", code)[1])
    seat = float(re.search(r"Throat=([0-9.]+)", code)[1])
    pivot = float(re.search(r"GripToPivot=([0-9.]+)", code)[1])

    def profile(name, columns):
        block = art.split(name+"[]={", 1)[1].split("};", 1)[0]
        return [tuple(map(float, row.split(",")[:columns])) for row in re.findall(r"\{([^{}]+)\}", block)]

    rings = profile("Rings", 5)
    lips = profile("Shape", 3)
    check(len(rings)>=12 and len(lips)>=8 and any(x==seat for x,_,_ in lips), "profile")
    check(all(a[0]>b[0] for a,b in zip(rings,rings[1:])), "reversed handle")
    check(all(a[0]<b[0] for a,b in zip(lips,lips[1:])), "reversed jaw")
    check(all(0 < w and 0 < d for x,y,z,w,d in rings), "zero handle")
    check(all(min(bottom,-bottom-.12)<top for _,bottom,top in lips), "inverted second bevel")
    check(all(bottom<top for x,bottom,top in lips), "inverted bevel")
    check("B.Lip=FMath::Min(B.Lip,-B.Lip-.12)" in art, "update bypass profile test")

    def edge(sign, degrees):
        a = math.radians(degrees)*sign
        contour = []
        for x,lip,back in lips:
            z = lip if sign>0 else -min(lip,-lip-.12)
            contour.append((math.cos(a)*x-math.sin(a)*z,math.sin(a)*x+math.cos(a)*z))
        def height(u):
            for (x0,z0),(x1,z1) in zip(contour,contour[1:]):
                if x0 <= u <= x1:
                    return z0+(z1-z0)*(u-x0)/(x1-x0)
            raise ValueError("outside blade")
        return height

    lever = float(re.search(r"HandleDegrees=([0-9.]+)", code)[1])
    clearance = 1.e9
    for step in range(91):
        radians = math.radians(lever*step/90)
        for x,y,z,w,d in rings:
            # In the closed pose a ring is clear either across the pin
            # or across the seam. This conservative bound encloses its flats.
            separation = max((z-d)*math.cos(radians)-x*math.sin(radians), y-w)
            clearance = min(clearance, 2*separation)
            check(separation>=0, (x,step,separation))
    gaps = []
    for step in range(91):
        degrees = angle*step/90
        upper,lower = edge(1,degrees),edge(-1,degrees)
        gaps.append(upper(seat)-lower(seat))
    check(all(a<b for a,b in zip(gaps,gaps[1:])), "binding at the cutting seat")
    check(gaps[0] < -.1 and gaps[-1] > 3.4, gaps[::90])
    check(-rings[-1][0]>pivot>4., "palm off grip")
    sweep = min(x[0] for x in edgecheck(lips,angle,seat,.66))
    check(sweep > 1.80, ('blocked 34 mm cable entry',sweep))
    return dict(path_diameter_cm=2*sweep,hinge_samples=len(gaps),seat_open_cm=gaps[-1],overlap_cm=-gaps[0],
                handle_clearance_bound_cm=clearance)


def cadence():
    def s(u):
        x = min(1.,max(0.,u))
        return x*x*(3-2*x)
    for hz in (10,24,30,60,120):
        for k in range(20):
            press=[]
            for i in range(-1,hz):
                t=(i+k/20)/hz
                p=s((t-.074)/.090)*(1-s((t-.223)/.135))
                r=s(t/.155)*(1-s((t-.245)/.255))
                check(0<=p<=1 and 0<=r<=1, (hz,t,r,p))
                if t<=0 or t>=.5:
                    check(not p and not r,"stale stroke")
                if p>=.99:
                    check(r>.94,"squeeze without reach")
                press.append(p)
            check(max(press) >= (.8 if hz==10 else .9999), (hz,k,max(press)))
    return 100

def edgecheck(lips,angle=22.,seat=5.55,z0=.66):
    # Insert the section from the open end along -X to the throat.
    # Minimum distance from all profile segments to the seating ray.
    def verts(s):
        a=math.radians(angle)*s
        front=[];back=[]
        def r(x,z):return (x*math.cos(a)-z*math.sin(a),x*math.sin(a)+z*math.cos(a))
        for x,lip,spine in lips:
            front.append(r(x,lip if s>0 else -min(lip,-lip-.12)))
            back.append(r(x,s*spine))
        return front+back[::-1]+front[:1]
    def margin(u,v):
        a,b=u[0]-seat,u[1]-z0
        dx,dy=v[0]-u[0],v[1]-u[1]
        points=[0.,1.,-(a*dx+b*dy)/(dx*dx+dy*dy)]
        if dx:points.append(-a/dx)
        if dy:points.append(-b/dy)
        return min((math.hypot(min(0,a+x*dx),b+x*dy),u,v,x) for x in points if 0<=x<=1)
    out=[]
    for side in (1,-1):
        line=verts(side)
        out.append(min(margin(u,v) for u,v in zip(line,line[1:])))
    return out


def verify_log(text, expected, contact_limit=None, both_views=False):
    # Only count acknowledged strokes. Check against an independent expected
    # number of committed splits, never against the number of button presses.
    check(expected>=0, "expected a nonnegative commit count")
    current = None
    strokes = []
    mounts = []
    approaches = set()
    for label, fields in re.findall(r"\bCUTTER_(DRAW|HAND|USE|STOW) ([^\r\n]+)",text):
        row = dict(s.split("=",1) for s in fields.split() if "=" in s)
        frame = int(row["f"])
        if label == "DRAW":
            check(current is None, "duplicate equip")
            current = dict(id=row["id"],frame=frame,count=0,visible=0,settled=0,active=None)
            mounts.append(current)
            continue
        check(current and row["id"]==current["id"] and frame>=current["frame"], ("stale hand",row))
        current["frame"]=frame
        if label == "STOW":
            check(int(row["strokes"])==current["count"] and current["visible"] and current["settled"],
                  ("missing hold or unmatched stow",row))
            current=None
            continue
        if label == "USE":
            check(current["active"] is None or current["active"]["returned"], ("overlapping proof",row))
            point=list(map(float,row["point"].split(",")))
            check(len(point)==3 and all(math.isfinite(x) for x in point),row)
            current["count"]+=1
            event=dict(peak=0.,gap=math.inf,returned=False)
            current["active"]=event
            strokes.append(event)
        check(int(row["stroke"])==current["count"],row)
        if label=="USE":
            continue
        draw,reach,pressure,angle,error,gap = (float(row[k]) for k in
            ("draw","reach","press","open_deg","palm_cm","gap_cm"))
        check(all(math.isfinite(x) for x in (draw,reach,pressure,angle,error,gap)),row)
        check(0<=draw<=1 and 0<=reach<=1 and 0<=pressure<=1 and
              abs(angle-46*(1-pressure))<.004 and error>=0,row)
        view=list(map(float,row["view"].split(",")))
        check(len(view)==3 and all(math.isfinite(x) for x in view),row)
        current["visible"]+=1
        if draw>=.999:
            check(error<.5,("palm residual",row))
            if not reach and not pressure:
                current["settled"]+=1
                approaches.add(int(row["first"]))
            if int(row["first"]) and not reach:
                check(view[0]>15,("throat behind the near body",row))
        event=current["active"]
        if event is None:
            check(pressure==reach==0 and gap==-1,("premature cut",row))
            continue
        check(gap>=0 and not (event["returned"] and (reach or pressure)),row)
        if pressure>=.985:
            check(draw>=.99 and reach>=.94,("squeezed during draw",row))
            event["gap"]=min(event["gap"],gap)
        event["peak"]=max(event["peak"],pressure)
        if event["peak"]>=.985 and pressure==0 and reach==0:
            event["returned"]=True
    check(current is None and mounts, "missing equip or final stow")
    check(len(strokes)==expected and all(x["returned"] for x in strokes),("missed release or commit",strokes))
    if both_views:
        check(approaches=={0,1}, "both settled perspectives required")
    gaps=[s["gap"] for s in strokes]
    if contact_limit is not None:
        check(gaps and max(gaps)<=contact_limit, ("world-space contact miss",gaps))
    return dict(equips=len(mounts),strokes=len(strokes),settled_views=sorted(approaches),
                closest_per_closure_cm=gaps,contact_gate_cm=contact_limit)


if __name__=="__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--character", type=Path, default=Path(__file__).resolve().parent.parent)
    cli.add_argument("--log",type=Path)
    cli.add_argument("--strokes",type=int)
    cli.add_argument("--contact-cm",type=float)
    cli.add_argument("--both-views",action="store_true")
    args=cli.parse_args()
    print("profile",geometry(args.character))
    print("stroke timing samples",cadence())
    if args.log is not None:
        if args.strokes is None:
            cli.error("supply --strokes from the field host's independent committed-split count")
        print("receipt",verify_log(args.log.read_text(errors="replace"),args.strokes,args.contact_cm,args.both_views))

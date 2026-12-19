"""A second flush of leaves on the original four Copse mounts.

Use the existing canes, berries and hinge weights at each level. Additional
spurs emerge from live cane knots. No independent roots or instance data.
"""
import json
from math import atan2, cos, hypot, sin, tau
from pathlib import Path
import sys

import Copse
import ValeAudit as audit
from ValeGeometry import (LEAF, STEM, Mesh, add, along, mix, mul, noise, ray,
                          right, shaft, strip, sub)

HABITS, SIZES, MATERIAL = Copse.HABITS, Copse.SIZES, Copse.MATERIAL
RECEIPT = Path(__file__).with_suffix(".json")
LIMITS = {r["name"]:r for r in json.loads(Path(Copse.__file__).with_suffix(".json").read_text())["forms"]}


BY_CODE = {r["code"]:r for r in LIMITS.values()}


def path(name):
    if name not in HABITS:
        raise KeyError(name)
    return Copse.ROOT+"/SM_Bower_"+name


def scaffold(source):
    # Preserve every non-leaf vertex, UV seam and original attachment.
    m = Mesh(source.lod)
    lookup = {}
    for i,uv in enumerate(source.uv1):
        if int(uv[0])==LEAF:
            continue
        lookup[i] = len(m.points)
        for dest,values in ((m.points,source.points),(m.normals,source.normals),(m.colors,source.colors),
                            (m.uv,source.uv),(m.uv1,source.uv1)):
            dest.append(values[i])
    m.faces = [tuple(lookup[k] for k in f) for f in source.faces if f[0] in lookup]
    m.buried = [lookup[k] for k in source.buried]
    m.anchors = list(source.anchors)
    return m


def inside(point, limits):
    # Same worst-case pitch about -8 cm and grade cone as ValeAudit.
    # Spare room for the terminal, never a clamp on individual vertices.
    x,y,z = point
    if any(a>v or b<v for a,b,v in zip(limits["minCm"],limits["maxCm"],point)):
        return False
    radius = hypot(x,y)
    angle = atan2(audit.CAP[1],1.)
    reach = radius*(2.-cos(angle)) + (z+8.)*sin(angle)
    dz = radius*audit.CAP[1]+(z+8.)*(1.-cos(angle))
    tilt = min(atan2(.32,1.),atan2(z+dz,reach))
    return (z-dz>1.1 and radius<=limits["radiusCm"] and reach+.16<=limits["sweptRadiusCm"] and
            reach*cos(tilt)+(z+dz)*sin(tilt)+.16<=limits["tiltedRadiusCm"])


def blade(m,h,p,a,key,age,weight,short):
    # The sheltered cohort has a longer petiole and broader lamina than
    # the small sun leaves on the tips. Keep the terminal curl distinct.
    def r(k):
        return noise(h.code+2401,key,k)
    size = (.94+.38*r(0))*(1.04-.24*age)*(.92 if short else 1.)
    length = h.length*size*(1.25 if h.code in (521,523) else 1.14)
    width = h.half*size*(1.47 if h.code in (521,523) else 1.28)
    width *= (1.,1.07,1.23,1.36)[m.lod]
    tint = mix(h.green,h.flush,age**4*(.33+.63*r(2)))
    if h.code==521 and r(3)<.075:
        tint = mix(tint,(.247,.048,.026),.59)
    tint = mul(tint,(.67 if short else .77)+.47*r(4))
    turn = .53*(r(5)-.5)
    rise = -.58+.86*r(6)+.93*age**3
    steps = (6,3,2,2)[m.lod]
    line,widths,weights = [],[],[]
    for k in range(steps+1):
        t = k/steps
        bow = .53+.43*r(7)
        line.append(add(p,ray(a+turn*t,length*t,length*t*(rise+bow*(1.-t)))))
        if h.code==522 and m.lod==0:
            # Rounded base, two shoulders and pointed central lobe.
            outline = (.018,.23,.89,.61,1.,.39,0.)[k]
        else:
            outline = sin(t*tau*.5)**(.88 if h.code==523 else .61)
            if h.code in (522,524):
                outline *= 1.24-.48*t
                if m.lod==0 and k%2:
                    outline *= .885
        widths.append(0. if k==steps else max(.058,width*outline))
        weights.append(weight+(1.-weight)*t*.37)
    start = len(m.points)
    strip(m,line,widths,right(a),tint,weights,LEAF,2 if m.lod<2 else 1,
          keel=.14+.14*r(8),twist=.79*(r(9)-.5),rim=.054 if not m.lod else 0.,fleck=.04)
    # Shorten the complete blade at its petiole where it reaches the
    # existing contract. Preserve curvature, normals and the exact hinge.
    limits = BY_CODE[h.code]
    points = m.points[start:]
    if not all(inside(v,limits) for v in points):
        for factor in (.85,.7,.52,.36,.23):
            fitted = [mix(p,v,factor) for v in points]
            if all(inside(v,limits) for v in fitted):
                m.points[start:] = fitted
                break
        else:
            raise ValueError((h.code,key,"shoot outside original envelope",p))


def flush(m,h,cane,i,level):
    # Bow the lower side branches into the space between canes, keeping
    # several bare older sections instead of a continuous collar.
    key = 100*i+level
    def r(k):
        return noise(h.code+712,key,k)
    p,hinge = cane[level]
    a = atan2(p[1],p[0])+(-1 if (i+level)%2 else 1)*(.82+.92*r(1))
    spread = min(h.reach*.61,h.length*2.1)*(.73+.42*r(2))
    rise = h.height*(.085+.112*r(3))
    length = 5 if h.code in (521,523) else 4
    points,weights = [p],[hinge]
    for j in range(length):
        t = (j+1)/length
        q = add(p,ray(a+.41*t,spread*t*(1.18-.18*t),rise*t*(1.57-.57*t)))
        points.append(q)
        weights.append(hinge+(1.-hinge)*t*.46)
    limits = BY_CODE[h.code]
    for factor in (1.,.81,.57,.35):
        fitted = [mix(p,q,factor) for q in points]
        if all(inside(q,limits) for q in fitted):
            break
    else:
        return
    for q,w in zip(fitted[1:],weights[1:]):
        m.marker("spur",q,w)
    if m.lod==3 and level>1:
        return
    first = (1,1,2,length-1)[m.lod]
    for j in range(first,length+1):
        b = a+.31+(-1 if j%2 else 1)*(1.37-.66*j/length+.53*r(10+j))
        blade(m,h,fitted[j],b,5000+key*10+j,j/length,weights[j],True)
    axis = [p]+fitted[first:]
    lock = [hinge]+weights[first:]
    if m.lod>=2:
        strip(m,axis,[.12]*(len(axis)-1)+[0.],right(a),h.bark,lock,STEM,keel=0.)
    else:
        shaft(m,axis,.16,mix(h.bark,h.flush,.18),lock,.31,3)


def model(name,lod):
    h = HABITS[name]
    m = scaffold(Copse.model(name,lod))
    knots = 6 if h.code in (521,523) else 5
    sprays = [(p,w) for tag,p,w in m.anchors if tag=="shoot"]
    canes = [(p,w) for tag,p,w in m.anchors if tag=="cane"]
    assert len(sprays)%knots==0 and len(canes)==7*h.canes
    for k in range(0,len(sprays),knots):
        tip = sub(sprays[k+knots-1][0],sprays[k][0])
        a = atan2(tip[1],tip[0])
        first = (0,0,1,knots-3)[lod]
        for j in range(first,knots):
            p,w = sprays[k+j]
            age = (1.+j)/knots
            turn = (-1 if j%2 else 1)*(1.73-.94*age+.73*noise(h.code,k+j,72))
            blade(m,h,p,a+turn,k+j,age,w,False)
    for i in range(h.canes):
        axis = canes[7*i:7*i+7]
        flush(m,h,axis,i,1)
        if i%4!=1:
            flush(m,h,axis,i,2)
        if i%3==2:
            flush(m,h,axis,i,3)
    return m


def profile(name,levels):
    row = audit.describe(name,levels,sys.modules[__name__],1.08,1.,.32,12500)
    base = LIMITS[name]
    for k in ("supportCm","sweptRadiusCm","tiltedRadiusCm","radiusCm","rootRadiusCm"):
        audit.require(row[k]<=base[k],name+" "+k)
    audit.require(row["maxCm"][2]<=base["maxCm"][2] and row["buriedCm"]==base["buriedCm"],"mount")
    row.update(code=base["code"],fruit=base["fruit"])
    for m in levels:
        audit.require(len(m.buried)==HABITS[name].canes*(6,4,3,3)[m.lod],"lost cane")
        audit.require(any(int(u)==Copse.FERTILE for u,_ in m.uv1)==(row["fruit"] and m.lod<2),"berry")
    audit.require(row["triangles"][3]<=base["triangles"][3],"distant budget")
    return row


def measure():
    return dict(revision=1, material=MATERIAL, materialSha256=audit.MATERIAL_SHA,
                screenSizes=SIZES, uniformScale=[.8,1.08], maxGrade=.32, pivotCm=list(audit.PIVOT),
                forms=[profile(name,[model(name,i) for i in range(4)]) for name in HABITS])


if __name__=="__main__":
    if sys.argv[1:]==["--emit"]:
        print(audit.encoded(measure()),end="")
    elif sys.argv[1:]==["--test"]:
        audit.require(json.loads(RECEIPT.read_text(encoding="utf-8"))==measure(),"recipe drift")
        print("PASS Bower")
    else:
        raise SystemExit("Bower.py [--test | --emit]")

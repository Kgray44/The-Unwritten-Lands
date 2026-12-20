"""Independent reach check on archived EMBODY_STEP samples at yaw zero.
Uses the actual measured leg and shoe. The support plane is a flat proxy
2 cm below the 90 cm standing capsule, not a replay of terrain hits.
No engine, gameplay or animation-graph execution.
"""
import math
from pathlib import Path


def ramp(x):
    t = min(1.,max(0.,x))
    return t*t*(3.-2.*t)


def dot(v,w):
    return sum(a*b for a,b in zip(v,w))


def delta(v,w):
    return tuple(a-b for a,b in zip(v,w))


def norm(v):
    n = math.hypot(*v)
    return tuple(t/n for t in v)


def arc(v,w,t):
    a = math.acos(min(1.,max(-1.,dot(v,w))))
    if a < 1.e-7:
        return w
    return tuple((i*math.sin((1.-t)*a)+j*math.sin(t*a))/math.sin(a) for i,j in zip(v,w))


def replay(path, new, start=0, stop=60):
    text = Path(path).read_text(errors="replace")
    assert "EMBODY_GROUND PASS" in text and "Log file closed" in text
    rows = [list(map(float,line.split("EMBODY_STEP ")[1].split()))
            for line in text.splitlines() if "EMBODY_STEP " in line]
    assert len(rows) == 198 and all(len(r)==38 and i==r[0] for i,r in enumerate(rows))
    results, prior = [], {}
    for row in rows[start:stop]:
        if not row[2]:
            continue
        base = row[7]-92.
        speed = math.hypot(row[8],row[9])
        drive = ramp((speed-20.)/135.) if new else 0.
        for side,k in [(-1,14),(1,26)]:
            hip,knee,foot,ball = [row[i:i+3] for i in range(k,k+12,3)]
            top,bot = math.dist(hip,knee),math.dist(knee,foot)
            ax,ay,az = delta(foot,hip)
            x,y,z = ax+13.-2.*drive,ay,az+46.-6.*drive
            ankle,toe = foot[2]-base,ball[2]-base
            swing = drive*ramp((toe-2.4)/6.5)*ramp((ankle-10.)/11.)
            initial = (x,y,z)
            if swing>.001:
                ray = norm(delta(ball,foot))
                if ray[2]<-.55:
                    ray = arc(ray,norm((1.,side*.16,-.52)),swing*ramp((-ray[2]-.55)/.15))
                room = min(ankle-12.,ankle+math.dist(ball,foot)*ray[2]-3.)
                if room>0.:
                    release = 1.-(1.-swing)**3
                    x += .52*max(0.,-x-10.)*release
                    y += side*max(0.,3.-y*side)*release
                    z -= min(room,max(0.,(.355*(top+bot)+z)*swing))
            if toe<=2.4 or ankle<=10.:
                assert (x,y,z)==initial
            distance = math.hypot(x,y,z)
            reach = max(abs(top-bot)+.1,min(distance,top+bot-.01))
            angle = math.degrees(math.acos((reach**2-top**2-bot**2)/(2*top*bot)))
            along = .5*(reach+(top*top-bot*bot)/reach)
            height = math.sqrt(max(0.,top*top-along*along))
            axis = norm((x,y,z))
            pole = (1.,side*.17,0.)
            bend = norm(delta(pole,[n*dot(axis,pole) for n in axis]))
            point = tuple(a*along+b*height for a,b in zip(axis,bend))
            assert abs(math.hypot(*point)-top)<.001 and abs(math.dist(point,[n*reach for n in axis])-bot)<.001
            step = math.dist(point,prior.get(side,point))
            prior[side] = point
            results.append((angle,point[0],step,abs(distance-reach),int(initial!=(x,y,z))))
    return dict(legs=len(results), flex=max(r[0] for r in results), back=sum(r[1]<0 for r in results),
                step=max(r[2] for r in results), miss=max(r[3] for r in results), changed=sum(r[4] for r in results))


if __name__=="__main__":
    import sys
    for report in sys.argv[1:]:
        for start,stop in ((0,12),(12,60),(60,96)):
            a = replay(report,False,start,stop)
            b = replay(report,True,start,stop)
            print(Path(report).name,start,stop,a,b)
            if not start:
                assert a==b
            else:
                assert b["flex"]<a["flex"] and b["step"]<a["step"] and b["back"]==0 and b["miss"]<.01

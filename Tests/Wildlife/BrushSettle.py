"""A blocked V10 threshold leg, from its actual sampled pose to the low hold.

Only the full 107 cm leg on the four formerly measured residents. The
existing server samples the actual interrupted time (even Before, which
can precede Now), anchors position and yaw, and settles lift over .12 s.
No acquisition, movement, admission or authority here.
"""
from pathlib import Path
from math import atan2, hypot
import runpy

HERE = Path(__file__).resolve().parent
run = runpy.run_path(str(HERE/'BrushRun.py'))
prior = runpy.run_path(str(HERE/'BrushEnvelope.py'))
field = runpy.run_path(str(HERE/'BrushField.py'))
turn,require = run['turn'],run['require']
smooth = run['brush']['smooth']
HEIGHT = 1.56
HOLD = .12
SPAN = 107.
START = .43


def angle(q):
    return 2.*atan2(q[2],q[3])


def prepare(m,key,phase,outward,span=SPAN,seconds=START,initial=0.):
    require(key in prior['keys'] and 0.<=phase<=1. and abs(span-SPAN)<.001 and
            abs(seconds-START)<1.e-6 and initial==0.,'not a measured low leg')
    size = prior['scale'](key)
    pose,feet,_ = run['pose'](m,phase,outward,size)
    end = run['brush']['posture'](0.,'LowHold')
    rest = {k:end.get(k,(0.,0.,0.,1.)) for k in pose}
    return pose,feet,rest,size,run['root'](phase)[1]


def at(m,stop,elapsed):
    pose,feet,rest,size,height = stop
    require(0.<=elapsed<=HOLD,'outside settle')
    w = smooth(elapsed/HOLD)
    q = {k:turn((1.-w)*angle(r)+w*angle(rest[k])) for k,r in pose.items()}
    tilt = angle(q['spine'])
    targets = {}
    margin = 100.
    for paw,((x,z),planted) in feet.items():
        dx = x-m.bind[paw][0]
        # Draw the toe up before recovering horizontal reach. A straight
        # joint blend drags the paw during changes in forequarter angle.
        lift = min(.78,.49*abs(dx)) if planted else min(.85,.18+.41*abs(dx))
        target = x-dx*w, z*(1.-w)+lift*4.*w*(1.-w)
        heel = -angle(pose[paw])*(1.-w)
        margin = min(margin,run['solve'](q,m.bind,paw,target,tilt,heel))
        targets[paw] = target
    return q,targets,margin,height*(1.-w)


def bridge(m,t):
    # End of a field hop to the first sample of the aligned low leg.
    # Keep shoulder/knee/wrist/pad tracks, including their neutral signs.
    q = field['angles'](m,'Bound',1.)
    q.update(run['brush']['posture'](t,'Duck'))
    return q

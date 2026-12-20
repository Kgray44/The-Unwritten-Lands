"""One exact private V10 skin. Core alone can run export() and trial()."""
import math
from pathlib import Path
import runpy

here = Path(__file__).resolve().parent
review = runpy.run_path(str(here/'OriginalReview.py'))
study = runpy.run_path(str(here/'BrushRefuge.py'))
require = review['require']
LABEL = 'BrushRefuge'
PIN = (1390124,'b22db5561fbb1ca91305524eb15113ef782c73e18deb19795e6f52b2b94a801f',
       240,27,study['ROLES'])
review['STUDIES'][LABEL] = PIN


def export():
    review['checkpoint']()
    raw = study['study']()
    review['checked'](LABEL,raw)
    review['checkpoint']()
    runpy.run_path(str(here/'ExportStudies.py'))['save'](LABEL+'-147.glb',[raw])
    review['source'](LABEL)


def height(role,t):
    if role=='Bound':
        return 52.*t*(1.-t)
    if role in ('LowIn','LowOut','Retreat'):
        return 6.24*t*(1.-t)
    if role=='Brake':
        stop = study['STOP']
        return 6.24*stop*(1.-stop)*(1.-study['smooth'](t))
    return 0.


class Contact:
    """Reconstruct the original sole surface on evaluated joint frames.

    This catches retarget and compression changes even when the joint
    origin is above ground. Requires separate native weight/mesh review.
    """
    def __init__(self):
        m = study['brush']['build']()
        self.size = study['prior']['scale'](study['KEY'])
        self.pads = {}
        for part,(a,b) in m.parts.items():
            if part.startswith('paw_'):
                for xyz,_,influences in m.points[a:b]:
                    joint, = influences.keys()
                    require(influences[joint]==1.,'changed sole weights')
                    self.pads.setdefault(joint,[]).append(tuple(x-y for x,y in zip(xyz,m.bind[joint])))
        require(len(self.pads)==8,'missing feet')
        self.reset()

    def reset(self):
        self.count = 0
        self.low = 1.e6
        self.minima = {}
        self.ends = {}

    def frame(self,role,t,actual):
        lowest = 100.
        for joint,offsets in self.pads.items():
            origin,axes = actual[joint]
            a,b,c = (axis[2] for axis in axes)
            z = origin[2]+min(a*x+b*y+c*h for x,y,h in offsets)
            lowest = min(lowest,z)
        level = lowest*self.size+height(role,t)
        require(level>=0.,f'{role} sole crosses level support at {t:.6f} by {-level:.6f} cm')
        self.low = min(self.low,level)
        self.minima[role] = min(level,self.minima.get(role,1.e6))
        if t in (0.,1.):
            self.ends[role,t] = actual
        self.count += 1

    def complete(self,sample,reach):
        require(self.count==len(PIN[4])*(PIN[2]+1) and set(self.minima)==set(PIN[4]),'partial grid')
        joins = [('Bound','Duck'),('Duck','LowIn'),('LowIn','LowHold'),
                 ('Brake','LowHold'),('Retreat','LowHold'),('LowOut','Recover')]
        for turn in ('PivotLeft','PivotRight'):
            joins.extend([('LowHold',turn),(turn,'Retreat'),(turn,'LowOut')])
        worst = 0.
        for a,b in joins:
            worst = max(worst,review['compare'](self.ends[a,1],self.ends[b,0],reach,.025))
        # The late cut is between the 203rd and 204th normalized intervals.
        moving = sample('LowOut',study['STOP'])
        worst = max(worst,review['compare'](moving,self.ends['Brake',0],reach,.025))
        summary = f'frames={self.count} sole_min_cm={self.low:.6f} join_bound_cm={worst:.6f} live=0'
        self.reset()
        return summary


def trial():
    return review['trial'](LABEL,Contact())

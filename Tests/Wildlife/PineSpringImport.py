"""Core-only UE 5.9 import to the separate PineSpring147 trial."""
from pathlib import Path
import math
import runpy
import sys

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
try:
    import PineSpring as spring
finally:
    sys.path.pop(0)
for script in (spring,spring.land):
    if Path(script.__file__).resolve().parent!=HERE:
        raise RuntimeError('different study directory')
review=runpy.run_path(str(HERE/'OriginalReview.py'))
require=review['require']
LABEL='PineSpring'
PIN=(375128,'47d367c2c2f8df93eddd30852691ebfb2152b98b99355b4a3bd1634807ab07a2',
     spring.RATE,43,spring.ROLES)
review['STUDIES'][LABEL]=PIN
CUTS=((0,(0,47,61,90,92,93,94,95)),(1,(0,17,82,95)),
      (2,(0,1,2,4,5,43,49,72)),(3,(2,15,39,48,67,90)))


def source():
    raw=spring.study(spring.land.esc['art']['build']())
    return raw,review['checked'](LABEL,raw)


def export():
    review['checkpoint']()
    raw,_=source()
    review['checkpoint']()
    runpy.run_path(str(HERE/'ExportStudies.py'))['save'](LABEL+'-147.glb',[raw])
    review['source'](LABEL)


class Catch:
    def __init__(self):
        esc=spring.land.esc
        self.bind=esc['binding'](esc['art']['build']())
        self.reset()

    def reset(self):
        self.ends={}
        self.poses=self.held=0
        self.worst=0.

    def frame(self,role,t,actual):
        self.poses+=1
        if t in (0.,1.):self.ends[role,t]=actual
        f=spring.frame(role,t)
        _,anchors,_=spring.pose(self.bind,role,t)
        for name,goal in anchors.items():
            x,y,z=actual[name][0]
            tip=spring.land.attach(*f,(x,z,y))
            distance=math.dist(goal,tip)
            require(distance<=.04,'plant drift '+role+' '+name)
            self.worst=max(self.worst,distance)
            self.held+=1

    def complete(self,sample,reach):
        require(self.poses==388 and len(self.ends)==8,'missing spring phase')
        seam=max(review['compare'](self.ends[a,1.],self.ends[b,0.],reach,.025)
                 for a,b in zip(spring.ROLES,spring.ROLES[1:]))
        for k,keys in CUTS:
            role=spring.ROLES[k]
            for i in keys:
                t=(i+.5)/spring.RATE
                self.frame(role,t,sample(role,t))
        require(self.poses==414 and self.held>880,'incomplete contacts')
        report=f'keys=388 cuts=26 anchors={self.held} seam_cm={seam:.7f} pad_cm={self.worst:.7f} live=0'
        self.reset()
        return report


def trial():
    require('audit' in review['trial'].__code__.co_varnames,'need private OriginalReview through 53213c2a')
    return review['trial'](LABEL,Catch())

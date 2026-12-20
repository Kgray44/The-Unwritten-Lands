"""Private 451 study. Only Core may call export() and trial()."""
from pathlib import Path
import math
import runpy

here = Path(__file__).resolve().parent
review = runpy.run_path(str(here/'OriginalReview.py'))
land = runpy.run_path(str(here/'PineLanding.py'))
require = review['require']
LABEL = 'PineLanding'
PIN = (268804,'8e7aeca264d96c13e34cc1d47200cf9fbbdc3e1f4dac240ee728aff79807374b',
       land['RATE'],43,land['ROLES'])
review['STUDIES'][LABEL] = PIN


def source():
    raw = land['study'](land['esc']['art']['build']())
    return raw,review['checked'](LABEL,raw)


def export():
    review['checkpoint']()
    raw,_ = source()
    review['checkpoint']()
    runpy.run_path(str(here/'ExportStudies.py'))['save'](LABEL+'-147.glb',[raw])
    review['source'](LABEL)


class Contacts:
    def __init__(self):
        self.bind = land['esc']['binding'](land['esc']['art']['build']())
        self.reset()

    def reset(self):
        self.count = self.held = self.worst = 0
        self.join = {}
        self.locks = {}

    def frame(self,role,t,actual):
        self.count += 1
        if (role,t) in ((PIN[4][0],1.),(PIN[4][1],0.)):
            self.join[role] = actual
        _,pads,_ = land['sample'](self.bind,role,t)
        frame = land['frame'](role,t)
        for name,target in pads.items():
            x,y,z = actual[name][0]
            pos = land['attach'](*frame,(x,z,y))
            self.worst = max(self.worst,math.dist(pos,target),math.dist(pos,self.locks.setdefault(name,pos)))
            self.held += 1
            require(self.worst<.04,'landing anchor exceeds 0.4 mm')

    def complete(self,sample,reach):
        require(self.count==194 and self.held==304 and len(self.locks)==4,'incomplete landing')
        jump = review['compare'](self.join[PIN[4][0]],self.join[PIN[4][1]],reach,.025)
        # Challenge interpolation during the fixed forefoot / moving hind transition.
        for k in (3,9,16,24,33,37,40,47,71,89):
            t = (k+.5)/land['RATE']
            self.frame(PIN[4][1],t,sample(PIN[4][1],t))
        summary = f'keys=194 cuts=10 anchors={self.held} join_cm={jump:.7f} pad_cm={self.worst:.7f} live=0'
        self.reset()
        return summary


def trial():
    return review['trial'](LABEL,Contacts())

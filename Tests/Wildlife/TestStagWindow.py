"""No engine required. Exercise the range and residency policy, then replay
a previous moving herd. Optionally check a real out-and-back trial log.
"""
import re
from pathlib import Path
import argparse


class Model:
    def __init__(self, editor=False):
        self.editor = editor
        self.trace = []
        self.checks = 0
        self.slot = None
        self.path = None
        self.near = None
        self.ready = False
        self.retry = 0.

    def tick(self,t,ds,*,path='trial',solo=True,loaded=True,approved=True,changed=False,valid=True):
        if self.path!=path or not solo or not path:
            if self.near is not None:
                self.trace.append('release' if loaded else 'cancel')
            self.slot,self.ready,self.near,self.retry = None,False,None,0.
            self.path = path
        if not solo or not path:
            return
        if not any(d<64 for d in ds):
            self.slot = None
            if self.near is not None and (t<self.near or t-self.near>=4.):
                self.trace.append('release' if loaded else 'cancel')
                self.near,self.ready,self.retry = None,False,0.
            return
        if self.near is None:
            self.trace.append('request')
        self.near = t
        limit,best = 48.,None
        for i,d in enumerate(ds):
            rank = d-6.*(self.slot==i)
            if rank<limit:
                limit,best = rank,i
        if best is None or not loaded or t<self.retry:
            self.slot = None
            return
        if approved and (self.editor or not self.ready or changed):
            self.checks += 1
        if not approved or not valid:
            self.slot,self.ready,self.retry = None,False,t+1.
            return
        self.slot,self.ready = best,True


def controls():
    for editor in (True,False):
        a = Model(editor)
        a.tick(0,[])
        a.tick(1,[64.])
        assert not a.trace
        a.tick(2,[63.99],loaded=False)
        a.tick(3,[48.])
        assert a.slot is None and a.trace==['request'] and not a.checks
        for i in range(40):
            a.tick(4+i*.025,[47.99])
        assert a.slot==0 and a.checks==(40 if editor else 1)
        a.tick(5,[53.99,47.995])
        assert a.slot==0
        a.tick(5.01,[54.,47.99])
        assert a.slot==1
        a.tick(5.1,[69.,54.])
        assert a.slot is None
        a.tick(9.09,[80.])
        assert a.trace==['request']
        a.tick(9.095,[44.])
        assert a.slot==0 and a.trace==['request']
        a.tick(9.1,[44.],approved=False)
        assert a.slot is None
        a.tick(9.2,[44.])
        assert a.slot is None
        a.tick(10.2,[44.],changed=True,valid=False)
        assert a.slot is None
        a.tick(11.3,[44.])
        assert a.slot==0
        a.tick(15.31,[])
        assert a.trace==['request','release'] and a.slot is None
        a.tick(16,[62.],loaded=False)
        a.tick(20,[65.],loaded=False)
        assert a.trace[-2:]==['request','cancel']
        a.tick(21,[10.])
        a.tick(21.1,[10.],path='other')
        assert a.trace[-3:]==['request','release','request']
        a.tick(21.2,[10.],path='other',solo=False)
        assert a.trace[-1]=='release' and a.slot is None
        a.tick(22,[10.])
        a.tick(1,[90.])
        assert a.trace[-1]=='release'
        a.tick(3,[10.])
        a.tick(4,[10.],path='')
        assert a.trace[-1]=='release' and a.slot is None
    print('PASS range, focus changes, approval, compile veto, retries, departure, cancel and travel')


def historical(path):
    rows = []
    for line in path.read_text(errors='replace').splitlines():
        if 'WILDS_PATH kind=8 ' not in line:
            continue
        r = dict(re.findall(r'(\w+)=([^ ]+)',line))
        if r.get('id')=='2830876376' and r['valid']=='1':
            x,y,_ = map(float,r['xyz'].split(','))
            rows.append((float(r['time']),x*.01,y*.01))
    assert len(rows)==989 and all(a[0]<b[0] for a,b in zip(rows,rows[1:]))
    # Stationary XY controls on the recorded lead only. No Z, rendering,
    # timing or actual loader results can be derived from this log.
    for east in (0.,-100.):
        a = Model()
        selected = 0
        old = False
        for t,x,y in rows:
            d = ((x-east)**2+y*y)**.5
            old = d<(54. if old else 48.)
            a.tick(t,[d])
            assert old==(a.slot==0)
            selected += old
        print('prior samples',len(rows),'east_m',east,'selected',selected,
              'warm events',a.trace,'full checks if cooked',a.checks)


def receipt(log):
    events = re.findall(r'WILDS_STAG_STREAM event=(\w+)',log.read_text(errors='replace'))
    assert events[:3]==['request','ready','release'] and events[3:5]==['request','ready'],events
    assert events[5:] in ([],['release']),events
    print('PASS native round trip stream events',events)


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--prior',type=Path)
    parser.add_argument('--round-trip',type=Path)
    args = parser.parse_args()
    controls()
    if args.prior:
        historical(args.prior)
    if args.round_trip:
        receipt(args.round_trip)

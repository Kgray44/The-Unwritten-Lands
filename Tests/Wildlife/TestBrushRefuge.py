"""In-memory derivative and current-generation late stop, no asset writes."""
from pathlib import Path
import math
import runpy

here = Path(__file__).resolve().parent
src = runpy.run_path(str(here/'BrushRefugeImport.py'))
study = src['study']
review = src['review']
require = src['require']
checks = runpy.run_path(str(here/'TestBrushTurn.py'))


def cut(raw):
    t = study['STOP']*study['RATE']
    i = math.floor(t)
    u = t-i
    for role,tracks,matrices in checks['decode'](raw):
        if role!='LowOut':
            continue
        def slerp(a,b):
            theta = math.acos(min(1.,checks['rig']['dot'](a,b)))
            if theta<1.e-8:
                return a
            f = math.sin(theta*(1.-u))/math.sin(theta)
            g = math.sin(theta*u)/math.sin(theta)
            return tuple(x*f+y*g for x,y in zip(a,b))
        mat = matrices({k:slerp(v[i],v[i+1]) for k,v in tracks.items()})
        def frame(m):
            order = (0,2,1)
            return (checks['rig']['cm'](checks['rig']['apply'](m,(0.,0.,0.))),
                    tuple(tuple(m[r][c] for r in order) for c in order))
        return {k:frame(mat[k]) for k in study['brush']['build']().bind}
    raise ValueError('no outward clip')


def test():
    raw = study['study']()
    label = src['LABEL']
    decoded = review['checked'](label,raw)
    audit = src['Contact']()
    for role,t,pose in review['frames'](label,decoded):
        audit.frame(role,t,pose)
    changed = dict(audit.ends['Brake',0])
    changed['front_left'] = ((10.,0.,-1.),review['IDENTITY'])
    for fn in (lambda:review['checked'](label,raw[:-1]),
               lambda:src['Contact']().frame('LowHold',0.,changed),
               lambda:review['compare'](audit.ends['Brake',0],changed,decoded[-1],.025)):
        try:
            fn()
        except ValueError:
            continue
        raise AssertionError('unexpected acceptance')
    def at(role,t):
        require(role=='LowOut' and t==study['STOP'],'unexpected cut')
        return cut(raw)
    print('PASS',audit.complete(at,decoded[-1]))
    m = study['brush']['build']()
    slack = 100.
    drift = old = 0.
    count = 0
    for key in study['prior']['keys']:
        size = study['prior']['scale'](key)
        for span in (3.01,16.7,39.,61.83,62.,62.1,79.22,study['SHORT'],113.5,115.):
            for i in range(114):
                t = i/113.
                _,targets,reach = study['retreat'](m,key,t,span)
                slack = min(slack,reach)
                for foot,((x,z),fixed) in targets.items():
                    if not fixed:
                        continue
                    progress = study['smooth'](t)
                    anchor = span*progress+(x-m.bind[foot][0])*size
                    expected = [0.,span]
                    if span>62.:
                        expected.append(span*study['run']['intervals'](foot)[1][2]/107.)
                    drift = max(drift,min(abs(k-anchor) for k in expected))
                    old = max(old,abs(107.-span)*progress)
                    count += 1
    print('shortened retry contacts',count,'minimum slack cm',slack,'anchor error cm',drift)
    require(slack>.2 and count and drift<1.e-5,'plant')


if __name__=='__main__':
    test()

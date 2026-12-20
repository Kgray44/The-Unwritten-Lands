"""Packed pose, floor and foot comparisons. CPU only, no asset writes."""
import math
from pathlib import Path
import sys
import BrushPass as p
import BrushPassImport as trial
import RefugeGrade as g
from RefugeGrade import np

a=trial.apron
require=p.require


def decode(data):
    return {k:(tracks,mat) for k,tracks,mat in a['angles']['decode'](data)}


def contacts(frame,m,control,curves):
    fixed,_,length,_,_=frame
    require(abs(length-p.a['LENGTH'])<1.e-10 and
            math.dist(p.a['UP'],(-fixed[0,2],fixed[2,2],-fixed[1,2]))<1.e-10,
            'changed face')
    for role in ('LowIn','LowOut','Retreat'):
        span=p.refuge['SHORT'] if role=='Retreat' else 107.
        inward=role!='LowOut'
        basis=fixed if inward else np.diag([-1.,-1.,1.])@fixed
        # Original, unsnapped stance windows, both endpoints included.
        # Sample two independent clock rates and the actual trial grid.
        times=set(a['probes'](role))
        for rate in (p.RATE,37,113):
            times.update(i/rate for i in range(rate+1))
        for paw in p.run['FEET']:
            for start,end,_ in p.run['intervals'](paw):
                for d in (start,end):
                    times.add(.5-math.sin(math.asin(1.-2.*d/107.)/3.))
        peaks=[0.,0.]
        counts={}
        for t in sorted(times):
            d,lift=p.run['root'](t)
            feet={}
            for paw in p.run['FEET']:
                for interval,(start,end,goal) in enumerate(p.run['intervals'](paw)):
                    if start-1.e-7<=d<=end+1.e-7:
                        feet[paw]=goal
                        counts[paw,interval]=counts.get((paw,interval),0)+1
            if not feet:
                continue
            anchor=basis[0]*(d*span/107.*length)+g.UP*lift
            for j,clips in enumerate((control,curves)):
                pose=a['prior']['evaluate'](*clips[role],m.bind,t)
                for paw,station in feet.items():
                    origin,axes=pose[paw]
                    for reach in (0.,1.6):
                        target=(np.array(m.bind[paw])+[reach,0.,0.])*p.SIZE@basis
                        target+=basis[0]*(station*span/107.*length)
                        actual=(np.array(origin)+reach*np.array(axes[0]))*p.SIZE@basis+anchor
                        peaks[j]=max(peaks[j],math.dist(target,actual))
        print(role,'loaded samples',sum(counts.values()),'planar / fitted mm',*(v*10. for v in peaks))
        require(len(counts)==12 and min(counts.values())>=4 and peaks[0]>.14 and peaks[1]<.016,
                'a missed or sliding contact')


def verify(offers,terrain):
    m=p.brush['build']()
    stop=p.brake(m)
    least=min(p.pose(m,k,i/361.,stop)[1] for k in p.LEGS for i in range(362))
    require(least>.25,'joint limit')
    print('extension slack mm',least*10.)
    frame=g.support(offers,terrain)
    raw=p.study()
    audit=trial.Passage(raw)
    src=audit.src
    curves=decode(raw)
    old=p.refuge['study']()
    g.review['checked'](g.trial.LABEL,old)
    contacts(frame,m,decode(old),curves)
    def sample(name,t):
        return a['prior']['evaluate'](*curves[name],src[-1],t)
    for name,t,pose in trial.review['frames'](trial.LABEL,src):
        audit.frame(name,t,pose)
    print('joins',len(audit.joins)+1,audit.complete(sample,src[-1]))
    # Deliberate wrong clock and shifted toe at the late cut.
    def reject(test):
        try:test()
        except ValueError:return
        raise AssertionError('missed invalid pose')
    brake=sample('Brake',0.)
    reject(lambda:audit.compare(brake,sample('LowOut',p.refuge['STOP']-.03)))
    shifted=dict(brake)
    pos,axes=shifted['front_left']
    shifted['front_left']=((pos[0],pos[1]+.1,pos[2]),axes)
    reject(lambda:audit.compare(brake,shifted))
    reject(lambda:trial.Passage(old))
    reject(lambda:p.pose(m,'LowOut',1.01,stop))
    results=g.continuous(raw,src,frame)
    require(set(results)==set(g.ROLES),'missing fitted motion')
    lower=np.min(list(results.values()),axis=0)
    print('floor and envelope lower bounds mm',np.round(lower*10.,6))
    require(min(lower)>.09,'compression reserve')
    # Both added short actions and every field / pivot track keep their
    # separate evidence only if the keys and bind pose remain identical.
    for study in (a['study'],p.refuge):
        prior=study['study']() if study is a['study'] else old
        label=study.get('LABEL',g.trial.LABEL)
        original=trial.review['checked'](label,prior)
        require(original[4:]==src[4:],'changed rig')
        for name,(keys,_) in decode(prior).items():
            if name not in p.LEGS:
                require(keys==curves[name][0],'altered control '+name)


if __name__=='__main__':
    verify(*map(Path,sys.argv[1:]))

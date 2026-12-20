"""Short forward recovery only, measured axis and original key.
Run with Offers.csv and WildwoodMixedCm.bin, no editor files produced.
"""
import math
from pathlib import Path
import sys
import BrushApron as a
import BrushApronImport as trial
import RefugeGrade as grade
from RefugeGrade import np

require=a.require


def analytic(m):
    minimum=100.
    count=0
    for span in (6.45,6.501,6.616,6.68,6.75):
        for i in range(173):
            t=i/172.
            pose,feet,slack=a.step(m,t,span)
            require(len(feet)>=1 and all(math.isfinite(x) for q in pose.values() for x in q),'swing')
            count+=len(feet)
            minimum=min(slack,minimum)
    require(minimum>.25,'leg extension')
    for span in (0.,6.44,6.76,107.,math.nan):
        try:a.step(m,.5,span)
        except ValueError:continue
        raise AssertionError('incompatible leg')
    print('extra foot contacts',count,'reach margin mm',minimum*10.)


def verify(offers,terrain):
    m=a.brush['build']()
    analytic(m)
    fixed,_,length,edges,limits=grade.support(offers,terrain)
    require(abs(a.LENGTH-length)<1.e-10 and math.dist(a.UP,(-fixed[0,2],fixed[2,2],-fixed[1,2]))<1.e-10,'changed face')
    raw=a.study()
    audit=trial.Apron(raw)
    src=audit.src
    body=grade.Body(src)
    curves={name:(tracks,matrices) for name,tracks,matrices in trial.angles['decode'](raw)}
    def at(name,t):
        return trial.prior['evaluate'](*curves[name],src[-1],t)
    for name,t,pose in trial.review['frames'](trial.LABEL,src):
        audit.frame(name,t,pose)
    print(audit.complete(at,src[-1]))
    vertical=fixed[:2]-(fixed[:2]@grade.UP)[:,None]*fixed[2]/fixed[2,2]
    planes=np.vstack((fixed[2],-fixed[2],fixed[1],-fixed[1],-fixed[0],fixed[0],edges,
                       vertical[0],-vertical[0],vertical[1],-vertical[1]))
    limits=np.array([0.,50.,24.,24.,87.,75.,*limits,75.,87.,24.,24.])
    norms=np.linalg.norm(planes,axis=1)
    scale=a.SIZE
    start=55.-a.SPAN
    # Rear test shape is moved 43 cm behind the accepted anchor. Its
    # forward plane is 39 cm behind. Compare to its entire half-space.
    forward=-fixed[0].copy()
    forward[2]=0.
    forward/=np.linalg.norm(forward)
    turn=np.diag([-1.,-1.,1.])
    for role in ('Attend','LastStep'):
        moving=role=='LastStep'
        tracks,_=curves[role]
        # Use the full 107 cm root bound for this 6.596 cm recovery.
        err=grade.bounds(src,'LowOut' if moving else 'LowHold',tracks,body.reach,length)
        best=np.full(len(planes),1.e6)
        slip=prior=0.
        gap=100.
        for i in range(2*a.RATE+1):
            t=i/(2*a.RATE)
            pose=at(role,t)
            progress=a.refuge['smooth'](t) if moving else 0.
            height=6.24*t*(1.-t) if moving else 0.
            anchor=-fixed[0]*((start+progress*a.SPAN)*length)+grade.UP*(.12+height)
            cloud=body.vertices(pose)@turn@fixed+anchor
            guard=.001+(max(err[max(0,(i-1)//2)],err[min(a.RATE-1,i//2)])-.001)/4.
            best=np.minimum(best,((cloud@planes.T).min(axis=0)+limits)/norms-guard)
            gap=min(gap,float((cloud@forward).min())-guard-start+39.)
            contacts=a.step(m,t)[1] if moving else dict.fromkeys(a.TIMES,0.)
            for paw,station in contacts.items():
                # Both tip and pad. Compare in the actual terrain frame
                # including lift, rather than the solver's flat reference.
                origin,axes=pose[paw]
                for reach in (0.,1.6):
                    shift=np.array([reach,0.,0.])
                    rest=(m.bind[paw]+shift)*scale
                    goal=rest@turn@fixed-fixed[0]*((start+station)*length)+grade.UP*.12
                    actual=(origin+shift@axes)*scale@turn@fixed+anchor
                    rigid=rest@turn@fixed+anchor
                    slip=max(slip,math.dist(goal,actual))
                    prior=max(prior,math.dist(goal,rigid))
        print(role,'rigid vs fitted mm',10.*prior,10.*slip,'floor support and rear gap mm',
              10.*best[0],10.*min(best[1:]),10.*gap)
        require(min(best)>.09 and gap>15. and slip<.02,'foot drift or clearance')


if __name__=='__main__':
    verify(*map(Path,sys.argv[1:]))

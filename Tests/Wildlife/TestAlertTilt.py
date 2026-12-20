"""First alert at 454. Equivalent rest frames may use different joint axes."""
from pathlib import Path
import math
import sys
import BrushArrival as run
from BrushArrival import np,require

Y=np.array([0.,1.,0.])
TURN={'neck':-.10,'ear_left':-.15,'ear_right':.105}


def axis(v,a):
    v=np.asarray(v,dtype=float)
    x,y,z=v/np.linalg.norm(v)
    k=np.array(((0.,-z,y),(z,0.,-x),(-y,x,0.)))
    return np.eye(3)+k*math.sin(a)+(k@k)*(1.-math.cos(a))


def local(frame,parent,basis,amount,correct):
    # Column vectors. Assign independent, compensated joint frames,
    # preserving the same skinned bind. Evaluate local rotations in the
    # same order as UE ConcatenateRotation, then undo the basis exchange.
    initial={k:(np.asarray(p),np.asarray(axes).T@basis[k]) for k,(p,axes) in frame.items()}
    new={}
    for k in basis:
        p,world=initial[k]
        if k not in parent:
            new[k]=p,world
            continue
        name=parent[k]
        anchor,prior=initial[name]
        rel=prior.T@world
        if k in TURN:
            unit=world.T@Y if correct else Y
            rel=rel@axis(unit,TURN[k]*amount)
        origin,adjusted=new[name]
        new[k]=origin+adjusted@(prior.T@(p-anchor)),adjusted@rel
    return {k:(p,(r@basis[k].T).T) for k,(p,r) in new.items()}


def test(glb):
    require(glb.stat().st_size==run.trial.PIN[0],'different size')
    raw=glb.read_bytes()
    src=run.trial.review['checked'](run.trial.LABEL,raw)
    body=run.grade.Body(src)
    curves,mat=next((q,m) for name,q,m in run.trial.apron['angles']['decode'](raw) if name=='Bound')
    frame=run.trial.apron['prior']['evaluate'](curves,mat,src[-1],0.)
    skin=body.vertices(frame)
    base={k:np.eye(3) for k in body.names}
    alternatives=[base,dict(base,ear_left=axis((1.,0.,0.),math.pi/2.)),
                  dict(base,neck=axis((0.,0.,1.),-math.pi/2.))]
    for phase in (.421,1.187,-1.713):
        alternatives.append({k:axis((i%5-2.,.75,1.-i%4),phase*(i+1))
                             for i,k in enumerate(body.names)})
    minimum=100.
    peak=0.
    baseline=0.
    shifts=[]
    fixed_parts=[slice(first,end) for name,(first,end) in run.mesh.parts.items()
                 if name.startswith(('paw_','haunch_')) or name=='tail']
    require(len(fixed_parts)==9,'missing stance geometry')
    for basis in alternatives:
        worst=0.
        for i in range(37):
            listen=math.sin(math.pi*i/36.)**2
            intended=body.vertices(run.cue(frame,listen))
            fixed=body.vertices(local(frame,src[4],basis,listen,True))
            previous=body.vertices(local(frame,src[4],basis,listen,False))
            def mm(p,q):
                return float(np.linalg.norm(p-q,axis=1).max())*10.
            worst=max(worst,mm(previous,intended))
            peak=max(peak,mm(fixed,intended))
            baseline=max(baseline,mm(fixed,skin))
            require(mm(fixed,intended)<1.e-7,'changed alert')
            floor,_=run.envelope(fixed@run.basis(0,0.)+run.here(0,0.),run.here(0,0.))
            minimum=min(minimum,10.*floor)
            for part in fixed_parts:
                require(mm(fixed[part],skin[part])<1.e-7,'moved planted pose')
        shifts.append(worst)
    require(shifts[0]<1.e-7 and min(shifts[1:])>1. and minimum>.5 and baseline>10.,'weak controls')
    print('poses',37*len(alternatives),'old max skin errors mm',*[round(x,4) for x in shifts])
    print('corrected worst mm',peak,'min floor mm',minimum,'max movement mm',baseline)


if __name__=='__main__':
    test(Path(sys.argv[1]))

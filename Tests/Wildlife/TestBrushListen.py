"""Stationary rabbit in admitted 454 only. No writes, player model or UE."""
from pathlib import Path
import argparse
import math
import BrushFit as fit
from BrushFit import path,trial,require,np

from BrushListen import step,ZERO,articulate,check


def model(glb):
    require(glb.stat().st_size==trial.trial.PIN[0],'wrong body')
    raw=glb.read_bytes()
    src=trial.trial.review['checked']('BrushWalk',raw)
    skin=fit.grade.Body(src)
    curves,mats=next((q,m) for name,q,m in trial.a['angles']['decode'](raw) if name=='LowHold')
    pose=trial.a['prior']['evaluate'](curves,mats,src[-1],0.)
    parts=trial.w.brush['build']().parts
    def at(rotation):
        return skin.vertices(articulate(pose,rotation))
    return at,parts


def inspect(glb):
    at,parts=model(glb)
    rest=at(ZERO)
    x,y=path.OUT
    up=np.array((.02,-.095,1.))
    up/=np.linalg.norm(up)
    forward=np.array((-x,-y,.02*x-.095*y))
    forward/=np.linalg.norm(forward)
    support=np.array((forward,np.cross(up,forward),up))
    origin=-52.*np.array((x,y,-.02*x+.095*y))+np.array((0.,0.,.12))
    headings=(0.,math.radians(-43.62008799878622),math.radians(43.62008799878622))
    def margin(cloud):
        local=cloud@support.T
        require(np.isfinite(cloud).all() and local[:,0].min()>0. and local[:,0].max()<87.
                and abs(local[:,1]).max()<24. and local[:,2].max()<50.,'box')
        # Same vertical projection, handoff faces and chamber as BrushFit.
        q=cloud+fit.LIP
        east,north=q[:,0]+30000.,q[:,1]-23600.
        vertical=local-local[:,2,None]*support[:,2]/support[2,2]
        other=min(87.-local[:,0].max(),24.-abs(local[:,1]).max(),50.-local[:,2].max(),
                  87.-vertical[:,0].max(),24.-abs(vertical[:,1]).max(),east.min(),north.min(),
                  (400.-east-north).min()/math.sqrt(2.))
        return local[:,2].min(),other
    # Check every 24 Hz trigger on one interval, including a fractional
    # clock shift. Reapproach at each instant and require smooth settling.
    checked=set()
    peak=np.zeros(4)
    lows=np.full(2,100.)
    moved=np.zeros(3)
    drift=0.
    for phase in (0.,.373):
        state=ZERO
        for i in range(74):
            state=step(state,3.-(i+phase)/24.)
            peak=np.maximum(peak,np.abs(state))
            if i==7:
                require(state[1]>.20 and state[0]==state[2]==state[3]==0.,'lost ear lead')
            abort=state
            for j in range(5):
                if abort not in checked:
                    checked.add(abort)
                    cloud=at(abort)
                    delta=np.linalg.norm(cloud-rest,axis=1)
                    changes=[]
                    for k in ('ear_left','ear_right','coat'):
                        a,z=parts[k]
                        changes.append(delta[a:z].max())
                    moved=np.maximum(moved,changes)
                    for k,(a,z) in parts.items():
                        if k.startswith(('paw_','haunch_')) or k=='tail':
                            drift=max(drift,float(delta[a:z].max()))
                    for yaw in headings:
                        placed=cloud@trial.yaw(yaw)@support+origin
                        lows=np.minimum(lows,margin(placed))
                prior=abort
                abort=step(abort,4.)
                require(all(abs(x)<=abs(y) for x,y in zip(abort,prior)),'abort overshoot')
                if j==3:
                    require(abort==ZERO,'late reapproach')
        require(state==ZERO,'pose left behind')
    require(all(peak>(.06,.25,.20,.06)) and all(moved>(.9,.6,.3)) and
            lows[0]>.09 and lows[1]>1. and drift<1.e-7,'unsupported check')
    print('poses',len(checked),'headings',len(headings),'ground, other mm',lows*10.,
          'left, right, coat mm',moved*10.,'support drift mm',drift*10.)


def controls():
    # The player returns mid-listen. Re-arm the clock, fold the ears,
    # complete a second safe interval, then pivot. No on-disk evidence.
    lines=[]
    state=ZERO
    clocks=[4.-i/24. for i in range(47)]+[5.-i/24. for i in range(121)]
    for i,d in enumerate(clocks):
        stamp=f'{i/24.:.6f}'
        state=step(state,d) if i>=6 else ZERO
        angles=','.join(f'{a:.9f}' for a in state)
        lines.append(f'WILDS_LISTEN generation=2 time={stamp} waiting={int(i>=6)} remaining={d:.9f} pitch={angles}\n')
        lines.append(f'WILDS_BRUSH role=LowHold u=0. yaw=0. time={stamp} generation=2 '
                     'vertices=1660 ground=.14 other=2. origin=0.,0.,0.\n')
    pivot=lines[-1].replace('LowHold','PivotLeft')
    log=''.join(lines)+pivot
    require(len(check(log,'Interrupt',2,fit.ROW.findall(log)))==len(clocks),'fixture')
    for wrong in (log.replace(lines[0],''),lines[0]+log,
                  log.replace('waiting=1 remaining=2.', 'waiting=0 remaining=2.'),
                  log.replace('pitch=0.', 'pitch=1.',1),
                  log.replace('WILDS_LISTEN generation=2','WILDS_LISTEN generation=1',1),
                  log.replace('remaining=4.','remaining=1.',1),
                  ''.join(lines[:80])+pivot,log+'WILDS_BRUSH fallback=pose\n'):
        try:
            check(wrong,'Interrupt',2,fit.ROW.findall(wrong))
        except (ValueError,AssertionError):
            continue
        raise AssertionError('invalid receipt')
    print('PASS reapproach and eight invalid controls')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('glb',type=Path)
    args=p.parse_args()
    controls()
    inspect(args.glb)

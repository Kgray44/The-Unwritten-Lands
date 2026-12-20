"""Strict reader and local joint replay for the optional stationary cue."""
import math
import re
from ReplayBrushWalk import np,require

LIMIT=(.016,.064,.052,.052)
ZERO=(0.,)*4
LISTEN=re.compile(r'WILDS_LISTEN generation=(\d+) time=([\d.]+) waiting=([01]) remaining=([-\d.]+) '
                  r'pitch=([-\d.]+),([-\d.]+),([-\d.]+),([-\d.]+)(?=\s|$)')


def step(previous,remaining):
    require(math.isfinite(remaining),'clock')
    t=3.-remaining
    def ease(u):
        u=min(1.,max(0.,u))
        return u*u*(3.-2.*u)
    def pulse(a,b,c):
        return ease((t-a)/(b-a))*ease((c-t)/(c-b))
    sniff=pulse(.41,.85,2.16)
    target=(-.061*sniff,.254*pulse(0.,.34,1.26),.207*pulse(.67,1.03,1.94),
            -.088*sniff*math.sin((t-.41)*17.))
    return tuple(min(p+v,max(p-v,q)) for p,q,v in zip(previous,target,LIMIT,strict=True))


def articulate(pose,rotation):
    adjusted=dict(pose)
    for value,name,branch in zip(rotation,('neck','ear_left','ear_right','nose'),
             (('neck','head','nose','jaw','ear_left','ear_right'),('ear_left',),
              ('ear_right',),('nose',)),strict=True):
        c,s=math.cos(value),math.sin(value)
        rotate=np.array(((c,0.,-s),(0.,1.,0.),(s,0.,c)))
        anchor=np.asarray(adjusted[name][0])
        for k in branch:
            p,a=adjusted[k]
            adjusted[k]=(np.asarray(p)-anchor)@rotate+anchor,a@rotate
    return adjusted


def check(area,mode,gen,frames):
    require(mode in ('Interrupt','Withdraw') and 'WILDS_BRUSH fallback=' not in area,'different route')
    motion_by_time={}
    require(len(frames)==area.count('WILDS_BRUSH role='),'lost body')
    rows=LISTEN.findall(area)
    require(frames and len(rows)==area.count('WILDS_LISTEN ')>0,'missing records')
    it=iter(rows)
    state=ZERO
    motion=0
    previous=None
    for role,_,_,stamp,g,*_ in frames:
        require(int(g)==int(gen),'generation')
        if role!='LowHold':
            require(state==ZERO,'carried into movement')
            previous=None
            continue
        row=next(it,None)
        require(row and row[:2]==(g,stamp),'missing held sample')
        waiting,remaining,*actual=map(float,row[2:])
        require(-60.<remaining<=6.501,'bad timer')
        if previous is not None:
            require(abs(previous-remaining-1./24.)<.0001 or remaining>=3.49,'accelerated')
        previous=remaining
        require(waiting or (state==ZERO and remaining>=3.),'motion too early')
        state=step(state,remaining) if waiting else ZERO
        require(math.dist(state,actual)<.00001,'wrong response')
        require(stamp not in motion_by_time,"repeated clock")
        motion_by_time[stamp]=state
        motion+=int(max(map(abs,state))>.01)
    require(next(it,None) is None and (mode!='Interrupt' or motion>20),'extra or static')
    return motion_by_time

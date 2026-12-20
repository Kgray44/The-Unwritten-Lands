"""Real BrushWalk-147 GLB against the late-blocker plane. No import or asset writes.
The offline path tests sampled positions, never establishes native collisions.
"""
import math
from pathlib import Path
import sys
import BrushFit as fit
import TestBrushWalk as source
from TestBrushWalk import grade, np, require, trial, yaw, w

STOP = grade.study['STOP']
SPAN = grade.study['SHORT']
HERE = 52.-SPAN
FACE = -55.-18.+4.                # nearest face of the route's obstacle, inward cm
HOP = float(np.float32(.43))
SETTLE = float(np.float32(.12))
HALF = .26
TURN = grade.study['turn']


def read(glb):
    raw=glb.read_bytes()
    src=trial.review['checked'](trial.LABEL,raw)
    tracks={k:(keys,mat) for k,keys,mat in source.a['angles']['decode'](raw)}
    def pose(role,u):
        return source.a['prior']['evaluate'](*tracks[role],src[-1],u)
    return grade.Body(src),pose,src[5]


def phase(i,resume,sign):
    # Time relative to the arming frame. Preserve both float leg durations
    # and the cut from the previous sample, not a fresh step at stop time.
    require(i>=0 and resume>=10 and sign in (-1,1),'clock')
    s=(15./24.-HALF)/HOP
    here=52.-107.*w.smooth(s)
    lift=1.56*4.*s*(1.-s)
    if i==0:
        return 'LowOut',s,math.pi,here,lift
    if i<resume:
        u=(i-1)/24./SETTLE
        if u<1.:
            return 'Brake',u,math.pi,here,float(np.float32(lift))*(1.-w.smooth(u))
        return 'LowHold',0.,math.pi,here,0.
    age=(i-resume)/24.
    if age<HALF:
        u=age/HALF
        return ('PivotRight' if sign==1 else 'PivotLeft'),u,math.pi+math.pi*sign*w.smooth(u),here,0.
    u=(age-HALF)/HOP
    if u<1.:
        return 'Retreat',u,0.,here+(52.-here)*w.smooth(u),1.56*4.*u*(1.-u)
    return 'LowHold',0.,0.,52.,0.


def full(role,u):
    station,heading,lift=grade.curve(role,u)
    return role,u,heading,station,lift


def packed(frame,skin,pose,sample):
    fixed,_,length,_,_=frame
    role,u,heading,station,lift=sample
    root=fixed[0]*(station*length)+grade.UP*(.12+lift)
    return skin.vertices(pose(role,u))@yaw(heading)@fixed+root


def planted(bind,actual,u,sign):
    # Independent tip and heel checks in the plane. A fixed root alone
    # does not exclude a skating pair of feet under a half turn.
    worst=rigid=loaded=0
    angle=math.pi*sign*w.smooth(u)
    for paw in TURN['run']['FEET']:
        name,_,held=TURN['knot'](w.smooth(u),math.pi*sign,paw.startswith('rear'))
        if not held:
            continue
        loaded+=1
        p,basis=actual[paw]
        for tip in (0.,1.6):
            rest=np.array(bind[paw])+[tip,0.,0.]
            target=rest@yaw(name)
            placed=(np.array(p)+tip*np.array(basis[0]))@yaw(angle)
            worst=max(worst,math.dist(target,placed)*grade.SIZE)
            rigid=max(rigid,math.dist(target,rest@yaw(angle))*grade.SIZE)
    require(loaded>=2,'lost both supports')
    return worst,rigid,loaded


def verify(offers,terrain,glb):
    frame=grade.support(offers,terrain)
    skin,pose,bind=read(glb)
    bodies=(skin,fit.quantize(skin))
    margin=source.envelope(frame)
    inward=frame[1][0]
    metrics=np.full((2,3),np.inf)
    slip=rigid=seam=0.
    loaded=count=0
    def inspect(sample):
        nonlocal count
        for j,b in enumerate(bodies):
            cloud=packed(frame,b,pose,sample)
            g=margin(cloud)
            gap=(cloud@inward).min()-FACE
            metrics[j]=np.minimum(metrics[j],(g[0],min(g[1:]),gap))
        count+=1

    for sign in (-1,1):
        for resume in (10,11,12,13):
            for i in range(resume+19):
                inspect(phase(i,resume,sign))
        turn='PivotLeft' if sign<0 else 'PivotRight'
        def pivot(u):
            return turn,u,math.pi+math.pi*sign*w.smooth(u),HERE,0.
        # Between-tick adversaries independent of both 24 and 240 Hz grids.
        # These are sampled checks, not continuous sweep guarantees.
        for j in range(114):
            u=j/113.
            inspect(pivot(u))
            a,b,n=planted(bind,pose(turn,u),u,sign)
            slip,rigid,loaded=max(a,slip),max(b,rigid),loaded+n
            if sign==1:
                for role in ('Brake','Retreat'):
                    inspect(full(role,u))
        for p,q in ((phase(0,10,sign),phase(1,10,sign)),
                    (full('Brake',1.),phase(4,10,sign)),
                    (phase(4,10,sign),pivot(0.)),
                    (pivot(1.),full('Retreat',0.)),
                    (full('Retreat',1.),phase(30,10,sign))):
            for b in bodies:
                delta=packed(frame,b,pose,p)-packed(frame,b,pose,q)
                seam=max(seam,float(np.linalg.norm(delta,axis=1).max()))
    print('poses per skin',count,'min floor, other, obstacle mm',np.round(metrics*10.,5).tolist())
    print('supports',loaded,'max heel/toe slip, rigid, seam mm',*(round(x*10.,6) for x in (slip,rigid,seam)))
    require(np.all(metrics>=[.05,1.,1.]) and seam<.025,'skin clearance or pose pop')
    require(slip<.01 and rigid>1.,'planted turn')
    # An outward endpoint substitution or rotating the square query with
    # the animal must fail independently of the actual skin result.
    good=HERE-FACE-20.
    wrong=HERE-FACE-20.*math.sqrt(2.)
    late=packed(frame,skin,pose,('LowOut',1.,math.pi,-55.,0.))
    through=(late@inward).min()-FACE
    require(.55<good<.65 and wrong<0. and through<0.,'lost obstruction controls')
    print('box, rotated control, through control mm',*(round(x*10.,5) for x in (good,wrong,through)))


if __name__=='__main__':
    verify(*map(Path,sys.argv[1:]))

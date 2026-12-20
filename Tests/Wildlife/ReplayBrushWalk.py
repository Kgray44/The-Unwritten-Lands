"""Offline dress rehearsal for matching Den149G + Den149H only.
Inputs must pass the full installed/restart and continuous path readers.
The host supplies the printed centre. Neither direction of a half turn
can be inferred from centre alone. Test both, selecting nothing in-game.
"""
from pathlib import Path
from collections import Counter
import math
import re
import sys
import InstalledRestore
import Trace454 as path
import TestBrushWalk as trial
from TestBrushWalk import grade, np, yaw, w, require

KEY=path.KEY
EVENT=path.EVENT
CUT=w.guard['CUT']
TURN=.26
HOP=.43
HOLD=.12


def choose(t,first,stop,again,sign):
    require(t>=0 and sign in (-1,1),'unsupported clock')
    side='Right' if sign==1 else 'Left'
    elapsed=t/24.
    half=sign*math.pi
    stopped=half*w.smooth(CUT)
    if elapsed<w.DURATION:
        u=elapsed/w.DURATION
        return 'EnterFold',u,w.swivel(u)
    if elapsed<w.DURATION+HOP:
        return 'LowIn',(elapsed-w.DURATION)/HOP,0.
    if first is None or t<first:
        return 'LowHold',0.,0.
    if t<stop:
        f=(t-first)/24./TURN
        return 'Pivot'+side,f,half*w.smooth(f)
    if t<again:
        f=(t-stop)/24./HOLD
        return ('Brace'+side,f,stopped) if f<1. else ('LowHold',0.,stopped)
    elapsed=(t-again)/24.
    if elapsed<TURN:
        f=elapsed/TURN
        return 'Finish'+side,f,stopped+(half-stopped)*w.smooth(f)
    if elapsed<TURN+HOP:
        return 'LowOut',(elapsed-TURN)/HOP,half
    # First accepted completely external frame. Later field behaviour is
    # outside this reader. Don't infer subsequent feeding from the clock.
    require(elapsed<TURN+HOP+1./24.,'outside confirmed exit')
    return 'Recover',0.,half


def schedule(text,mode,gen):
    tag=f'key={KEY} id={EVENT} '
    raw=re.findall(r'WILDS_WARREN '+tag+r'phase=(\d) clock=([\d.]+) '
                   r'from=X=([-\d.]+) Y=([-\d.]+) Z=[-\d.]+ to=X=([-\d.]+) Y=([-\d.]+) ',text)
    require(mode in ('Withdraw','Interrupt') and
            ''.join(x[0] for x in raw)==('112' if mode=='Withdraw' else '11244'),
            'different stage sequence')
    x,y,z,v=map(float,raw[1][2:])
    u,q=-path.OUT[0],-path.OUT[1]
    angle=math.atan2(u*(v-y)-q*(z-x),u*(z-x)+q*(v-y))
    require(abs(angle-w.ANGLE)<.00005 and raw[1][4:]==raw[2][2:4],'different last landing')
    start=path.tick(raw[2][1])
    if mode=='Withdraw':
        return start,None,None,None
    first,again=(path.tick(x[1])-start for x in raw[3:])
    prev,stop=(path.tick(s)-start for s in path.only(
        rf'WILDS_EXIT_HOLD key={KEY} generation={gen} previous=([\d.]+) clock=([\d.]+)',text))
    require(first>=24 and prev-first==2 and stop-prev==1 and again-stop>=84 and raw[3][2:]==raw[4][2:],
            'unmatched interrupt pose')
    return start,first,stop,again


def replay(data,record,frame,skin,pose):
    mode,gen,number=record[:3]
    fixed,_,_,_,_=frame
    margin=trial.envelope(frame)
    trace=data.split(f'WILDS_WALK start={KEY} ')[1].split('WILDS_WALK stop=pass')[0]
    start,first,stop,again=schedule(trace,mode,gen)
    anchors=re.findall(rf'WILDS_PATH kind=5 id={path.MEMBER} time=([\d.]+) '
                       r'xyz=([-\d.]+),([-\d.]+),([-\d.]+) valid=1 ',trace)
    center=np.array([*path.LIP,path.plane(*path.LIP)])
    lowest=np.full(13,1.e6)
    counts=Counter()
    # Place all vertices at actual published centres. Keep positions
    # rounded as logged. No resampling or hard-coded scene translations.
    for clock,x,y,z in anchors:
        step=path.tick(clock)-start
        if step<0:
            continue
        origin=np.array([float(x),float(y),float(z)-11.82*grade.SIZE])-center
        for sign in ((-1,1) if first is not None and step>=first else (1,)):
            role,u,theta=choose(step,first,stop,again,sign)
            require(0.<=u<=1.,'unfitted phase')
            if sign==1:
                counts[role]+=1
            cloud=skin.vertices(pose(role,u))@yaw(theta)@fixed+origin
            lowest=np.minimum(lowest,margin(cloud))
    expected={'EnterFold','LowIn','LowHold'}
    if first is not None:
        expected.update(('PivotRight','BraceRight','FinishRight','LowOut','Recover'))
    require(set(counts)==expected and counts.total()==number and min(lowest)>.09,
            'incomplete or unsupported route')
    print(mode,gen,dict(counts),'observed centre replay min floor and other mm',
          round(10.*lowest[0],5),round(10.*min(lowest[1:]),5))
    return counts


def verify(offers,terrain,profile,stamp,first,load):
    require(__debug__ and profile.name.startswith('BookRoute-') and profile.parent.name=='Tests',
            'private route only')
    texts=[p.read_text(errors='replace') for p in (first,load)]
    digest=InstalledRestore.ShelterRestore.cove().snapshot(profile)
    InstalledRestore.verify(*texts,stamp,digest,profile.resolve(strict=True))
    frame=grade.support(offers,terrain)
    _,skin,_,pose=trial.unpack()
    visits=[]
    for text in texts:
        records=path.check(text)
        for data,record in zip(text.split('VALLEY_GENESIS recipe=8')[1:],records,strict=True):
            evidence=InstalledRestore.evidence(data,record[1],record[0]=='Withdraw')
            require(evidence[2]=='219108','different face')
            visits.append(replay(data,record,frame,skin,pose))
    require(len(visits)==3 and visits[1]==visits[2],'return timing changed')
    print('complete frames',sum(v.total() for v in visits))
    # The root timing alone cannot distinguish all incompatible postures.
    # A nearly identical run with another approach, cut or leg must fail.
    data=texts[0].split('VALLEY_GENESIS recipe=8')[1]
    for bad in (data.replace('-30014.781','-30015.781'),
                data.replace('57.125002','57.083335'),
                data.replace('57.166668','57.208335'),
                data.replace('62.792','58.792'),
                data.replace('phase=2 clock=46.042','phase=4 clock=46.042')):
        try:schedule(bad,'Interrupt',2)
        except (ValueError,AssertionError):continue
        raise AssertionError('accepted a different clock')
    print('rejected five mismatched entries and holds')


if __name__=='__main__':
    a,b,c,d,e,f=sys.argv[1:]
    verify(Path(a),Path(b),Path(c),d,Path(e),Path(f))

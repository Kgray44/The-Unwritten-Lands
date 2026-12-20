"""Review only a complete standalone 3303 Block visit. Never grants a site."""
from pathlib import Path
import math
import re
import sys
import TestBrushBlock as block
from TestBrushBlock import fit, source, w, np, grade
from Trace454 import KEY, EVENT, MEMBER, require, only, tick
import Trace454 as path

GAP=re.compile(r'WILDS_BRAKE key=(\d+) generation=(\d+) time=([\d.]+) gap_cm=([\d.]+)(?=\s|$)')


def timing(data,gen):
    legs=re.findall(rf'WILDS_WARREN key={KEY} id={EVENT} phase=(\d) clock=([\d.]+)',data)
    require(''.join(p for p,_ in legs)=='112424','wrong number or sequence of legs')
    start,first,resume,final=[tick(t) for _,t in legs[2:]]
    tag=rf'{KEY} generation={gen} clock=([\d.]+)'
    arm=tick(only('WILDS_BLOCK armed='+tag,data))
    removed=tick(only('WILDS_BLOCK removed='+tag,data))
    previous,stop=map(tick,only(rf'WILDS_STEP_STOP key={KEY} generation={gen} phase=4 '
                                r'previous=([\d.]+) clock=([\d.]+)',data))
    end=tick(only(rf'WILDS_WALK stop=pass key={KEY} clock=([\d.]+)',data))
    require(first>=start+24 and first+15==arm==previous and stop==arm+1 and
            resume>=stop+9 and removed>=resume+100 and final>removed and end==final+18,
            'unmeasured interruption or second exit')
    return start,first,arm,resume,removed,final,end


def motion(t,clocks,signs):
    start,first,arm,resume,removed,final,end=clocks
    if t<first:
        role,u,yaw=fit.study.choose(t-start,None,None,None,1)
        if role=='EnterFold':
            return role,u,yaw,-55.,0.
        return block.full(role,u)
    if arm<=t<final:
        return block.phase(t-arm,resume-arm,signs[1])
    age=(t-(first if t<arm else final))/24.
    sign=signs[0 if t<arm else 2]
    if age<block.HALF:
        u=age/block.HALF
        return ('PivotRight' if sign>0 else 'PivotLeft'),u,sign*math.pi*w.smooth(u),52.,0.
    u=(age-block.HALF)/block.HOP
    if u>=1.:
        require(t==end-1,'extra outside frame')
        return 'Recover',0.,math.pi,-55.,0.
    return block.full('LowOut',u)


def records(data,gen,clocks):
    start,first,arm,resume,removed,final,end=clocks
    world=only(rf'WILDS_VISIT app=\w+ world=(\w+) key={KEY} ',data)
    begin=f'WILDS_BRUSH begin={gen} key={KEY} id={MEMBER} world={world} event={EVENT}'
    finish=f'WILDS_BRUSH end={gen} sampled=1 rejected=0'
    rows=list(fit.ROW.finditer(data))
    obstacles=list(GAP.finditer(data))
    require(data.count('WILDS_BRUSH ')==len(rows)+2 and data.count(begin)==data.count(finish)==1 and
            len(rows)==end-start and len(obstacles)==removed-arm==data.count('WILDS_BRAKE ') and
            data.index('WILDS_WALK start=')<data.index(begin)<rows[0].start()<rows[-1].end()
            <data.index('WILDS_WALK stop=pass')<data.index(finish)<data.index('WILDS_COVER end='),
            'missing or rejected skin')
    require(rows[arm-start-1].end()<data.index('WILDS_BLOCK armed=')<obstacles[0].start() and
            rows[arm-start].end()<data.index('WILDS_STEP_STOP ')<obstacles[1].start() and
            rows[removed-start-1].end()<data.index('WILDS_BLOCK removed=')<rows[removed-start].start(),
            'unbound obstacle')
    gaps={}
    for t,h in enumerate(obstacles,arm):
        key,g,now,v=h.groups()
        require(int(key)==KEY and int(g)==gen and tick(now)==t and float(v)>=1. and
                rows[t-start-1].end()<h.start()<rows[t-start].start(),'missing live plane')
        gaps[t]=float(v)
    anchors=[(tick(t),np.array([float(x),float(y),float(z)-fit.OFFSET]))
             for t,x,y,z in re.findall(rf'WILDS_PATH kind=5 id={MEMBER} time=([\d.]+) '
                                         r'xyz=([-\d.]+),([-\d.]+),([-\d.]+) valid=1 ',data)
             if start<=tick(t)<end]
    require(len(anchors)==len(rows) and len({r[6] for r in rows})==1,'lost or changed body')
    signs=tuple(1 if rows[t-start][1]=='PivotRight' else -1 for t in (first,resume,final))
    for t,(r,(clock,origin)) in enumerate(zip(rows,anchors,strict=True),start):
        name,u,yaw,now,g,n,floor,other,x,y,z=r.groups()
        expected,phase,angle,station,lift=motion(t,clocks,signs)
        require(int(g)==gen and 1660<=int(n)<=9684 and tick(now)==t==clock and name==expected and
                abs(float(u)-phase)<.0001 and abs(math.remainder(float(yaw)-math.degrees(angle),360.))<.006,
                'role, generation, phase, or yaw')
        require(max(abs(np.array([float(x),float(y),float(z)])-origin))<.0052 and
                abs(path.station(*origin[:2])+station)<.02 and
                abs(origin[2]-path.plane(*origin[:2])-.12-lift)<.012 and
                .05<=float(floor)<4. and 1.<=float(other)<=24.,'member or ground')
    return rows,gaps,anchors,signs


def compare(data,gen,clocks,frame,skin,pose):
    rows,gaps,anchors,signs=records(data,gen,clocks)
    halfspace=source.envelope(frame)
    error=0.
    for row,(t,origin) in zip(rows,anchors,strict=True):
        role,u,heading,_,_=motion(t,clocks,signs)
        points=skin.vertices(pose(role,u))@source.yaw(heading)@frame[0]+origin-fit.LIP
        margin=halfspace(points)
        error=max(error,abs(margin[0]-float(row[7])),abs(min(margin[1:])-float(row[8])))
        if t in gaps:
            error=max(error,abs((points@frame[1][0]).min()-block.FACE-gaps[t]))
    require(error<=.085,'measured skin differs by over .85 mm')
    return len(rows),len(gaps),signs,round(min(gaps.values())*10.,4),round(error*10.,4)


def verify(log,offers,terrain,glb):
    text=log.read_text(errors='replace')
    record,=path.check(text)
    mode,gen,n=record[:3]
    require(mode=='Block' and all(t not in text for t in ('WILDS_LISTEN ','WILDS_RUN ')),'wrong control')
    path.live.arch(text,3303,False)
    data=text.split('VALLEY_GENESIS recipe=8')[1]
    path.live.installation(data,3303,blocked=True)
    require(path.walk.cover(data,KEY,gen,0.,'Wildwood')==str(EVENT),'wrong cover')
    require(data.count('WILDS_SUPPORT ')==data.count(' face=219108 probes=9 ')==3,'changed floor')
    require(len(re.findall(rf'WILDS_HIDE key={KEY} generation={gen} clock=[\d.]+ along=-0\.5200\b',data))==2,
            'expected two confirmed occupancies')
    clocks=timing(data,gen)
    require(n==clocks[-1]-clocks[0],'wrong frame count')
    skin,pose,_=block.read(glb)
    result=compare(data,gen,clocks,grade.support(offers,terrain),skin,pose)
    print('PASS frames, box frames, turn signs, minimum blocker and maximum error mm',*result)


if __name__=='__main__':
    verify(*map(Path,sys.argv[1:]))

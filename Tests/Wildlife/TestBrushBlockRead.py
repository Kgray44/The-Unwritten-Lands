"""In-memory protocol test. Never writes, accepts or synthesizes an installed receipt."""
from pathlib import Path
import math
import re
import sys
import BrushBlockRead as read
from BrushBlockRead import block, fit, source, grade, np, require, KEY, EVENT, MEMBER


def fake(frame,skin,pose,gen,clocks,signs):
    start,first,arm,resume,removed,final,end=clocks
    margin=source.envelope(frame)
    lines=[f'WILDS_VISIT app=fixture world=fixture key={KEY} ',
           f'WILDS_WALK start={KEY} mode=Block generation={gen} ',
           f'WILDS_BRUSH begin={gen} key={KEY} id={MEMBER} world=fixture event={EVENT}']
    def leg(phase,t):
        lines.append(f'WILDS_WARREN key={KEY} id={EVENT} phase={phase} clock={t/24.:.3f}')
    leg(1,start-30)
    leg(1,start-10)
    for t in range(start,end):
        clock=t/24.
        if t in (start,resume):
            leg(2,t)
        if t in (first,final):
            leg(4,t)
        if t==arm:
            lines.append(f'WILDS_BLOCK armed={KEY} generation={gen} clock={clock:.6f}')
        if t==arm+1:
            lines.append(f'WILDS_STEP_STOP key={KEY} generation={gen} phase=4 previous={arm/24.:.6f} clock={clock:.6f}')
        if t==removed:
            lines.append(f'WILDS_BLOCK removed={KEY} generation={gen} clock={clock:.6f}')
        sample=read.motion(t,clocks,signs)
        name,u,heading,station,lift=sample
        points=block.packed(frame,skin,pose,sample)
        g=margin(points)
        origin=frame[0][0]*station*frame[2]+grade.UP*(.12+lift)+fit.LIP
        x,y,z=origin
        lines.append(f'WILDS_PATH kind=5 id={MEMBER} time={clock:.3f} xyz={x:.3f},{y:.3f},{z+fit.OFFSET:.3f} valid=1 ')
        if arm<=t<removed:
            gap=(points@frame[1][0]).min()-block.FACE
            lines.append(f'WILDS_BRAKE key={KEY} generation={gen} time={clock:.6f} gap_cm={gap:.6f}')
        lines.append(f'WILDS_BRUSH role={name} u={u:.7f} yaw={math.remainder(math.degrees(heading),360.):.5f} '
                     f'time={clock:.6f} generation={gen} vertices=1660 ground={g[0]:.6f} other={min(g[1:]):.6f} '
                     f'origin={x:.4f},{y:.4f},{z:.4f}')
    lines.extend((f'WILDS_WALK stop=pass key={KEY} clock={end/24.:.3f}',
                  f'WILDS_BRUSH end={gen} sampled=1 rejected=0',f'WILDS_COVER end={gen}'))
    return '\n'.join(lines)+'\n'


def verify(offers,terrain,glb):
    frame=grade.support(offers,terrain)
    skin,pose,_=block.read(glb)
    stress=fit.quantize(skin)
    count=0
    gen=9
    for retry,signs in ((10,(1,-1,1)),(12,(-1,1,-1))):
        clocks=(1100,1190,1205,1205+retry,1328,1346,1364)
        data=fake(frame,stress,pose,gen,clocks,signs)
        require(read.timing(data,gen)==clocks,'clock')
        result=read.compare(data,gen,clocks,frame,skin,pose)
        require(result[2]==signs,'lost pivot sign')
        print('fixture only',*result)
        bad=[data.replace(a,b,1) for a,b in (
            ('role=Brake','role=LowHold'),('role=Retreat','role=LowIn'),
            ('rejected=0','rejected=1'),('generation=9 time=','generation=8 time='),
            ('WILDS_BRAKE key=','WILDS_BRAKE key=0X'),('ground=','ground=-'),
            ('WILDS_BLOCK removed=','WILDS_BLOCK removed=03'),
            ('vertices=1660','vertices=1661'),('role=EnterFold','role=Bound'),
            ('role=Brake u=0.0000000','role=Brake u=0.0010000'),
            ('WILDS_BRUSH end=','WILDS_BRUSH fallback=stale\nWILDS_BRUSH end='))]
        bad.extend((re.sub('yaw=[-.0-9]+','yaw=12',data,count=1),
                    re.sub('origin=[-.0-9]+','origin=12',data,count=1),
                    re.sub('previous=[.0-9]+','previous=0',data,count=1),
                    re.sub('gap_cm=[.0-9]+','gap_cm=99',data,count=1)))
        for i,corrupt in enumerate(bad):
            require(corrupt!=data,'control missing '+str(i))
            try:
                stamps=read.timing(corrupt,gen)
                if i==len(bad)-1:
                    read.compare(corrupt,gen,stamps,frame,skin,pose)
                else:
                    read.records(corrupt,gen,stamps)
            except ValueError:
                count+=1
            else:
                raise AssertionError('bad control '+str(i))
    print('rejected',count)


if __name__=='__main__':
    verify(*map(Path,sys.argv[1:]))

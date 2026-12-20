"""Move only the review pawn. The animal receives no event or target time."""
import argparse
import math
import re
import struct
import PineCrossing as pine
from pathlib import Path
import PineGlade as glade


def commands(mode,film=False,returning=False):
    base=glade.view['commands']()
    steps=base.split(',')
    if mode=='Approach':
        # Sight, walking footfall, pause, withdrawal
        steps.extend(['1330:Genesis.BookRoute PineFoot','1350:Input.+key W','1356:Input.-key W',
                      '1490:Input.+key S','1538:Input.-key S'])
    if mode=='Interrupt':
        steps.extend(['1457:Genesis.BookRoute PineFoot','1458:Input.+key W','1464:Input.-key W',
                      '1510:Input.+key S','1558:Input.-key S'])
        shots=[*range(1449,1475),1490,1530,1564,1620,*range(1660,1790)]
    else:
        shots=[1346,1354,1370,1438,1497,1548,1650,1700,1770]
    if film:
        shots=range(1449,1808 if returning else 1758) if mode=='Interrupt' else range(1325,1369)
    steps.extend(f'{i}:Shot' for i in shots)
    return ','.join(sorted(steps,key=lambda r:int(r.split(':',1)[0])))


def read(log,returning=False):
    ids,_=glade.check(log)
    if len(ids)!=22:
        raise ValueError('wrong plant roster')
    args,=re.findall(r'LogInit: Command Line: (.+)',log)
    if not {'-PineChoice','-PineGladeMotion','-PineSpring','-PineGlade','-fps=24'}<=set(args.split()):
        raise ValueError('wrong trial')
    if '-PineGladeDetail' in args.split():
        raise ValueError('wrong timebase')
    def rows(label):
        for hit in re.finditer(r'\]\[\s*(\d+)\]LogTemp: Display: '+label+r' ([^\r\n]+)',log):
            yield int(hit[1]),dict(token.split('=',1) for token in hit[2].split())
    _,ready=next(rows('PINE_READY'))
    planted,=rows('STORM_PLANTS')
    generation=planted[1]['generation']
    glade.require(ready['generation']==generation and log.index('STORM_PLANTS ')<log.index('PINE_CHOICE ')
                  <log.index('PINE_PREVIEW ')<log.index('WOODLAND_RETIRE '),'stale crossing')
    steps=list(rows('PINE_CHOICE'))
    motion=list(rows('PINE_PREVIEW'))
    glade.require(('-PineReturn' in args.split())==returning,'unexpected continuation')
    if returning:
        import PineScene
        samples=PineScene.path_samples(24)
        PineScene.inspect_return(log,[line for line in log.splitlines() if 'PINE_PREVIEW ' in line],
                                 samples,24,generation)
    else:
        samples=list(struct.iter_unpack('<I10f',pine.crossing(24)))
    previous=None
    wary=False
    deadline=-1.
    cursor=0
    cues=set()
    held=set()
    released={}
    actual=0
    for i,(frame,q) in enumerate(steps):
        now,speed,distance,rain,until=map(float,[q[k] for k in ('time','speed','range','rain','until')])
        cue=int(q['cue'])
        glade.require(q['ticket']==generation and int(q['cursor'])==cursor<len(samples) and
                      frame==(int(ready['start'])+i)%1000 and all(map(math.isfinite,(now,speed,distance,rain,until)))
                      and min(speed,distance,rain)>=0. and 0<=cue<=2 and
                      (previous is None or abs(now-previous-1./24)<.00005),'stale or skipped tick')
        if wary and cue==0:
            glade.require(4.9999<=until-now<=6.6001,'abbreviated watch')
            deadline=until
        glade.require(deadline==until,'changed watch without lost cue')
        previous=now
        wary=cue!=0
        if wary:
            cues.add(cue)
        support=cursor in (0,13)
        allowed=not wary and now>=until and rain<.12
        glade.require(int(q['checked'])==int(support and allowed) and q['open'] in ('0','1')
                      and int(q['open'])<=int(q['checked']),'wrong launch check')
        wait=support and q['open']=='0'
        glade.require(int(q['wait'])==int(wait),'held midair or unchecked departure')
        if wait:
            if rain<.12 and (wary or now<until):
                held.add(cursor)
            continue
        if support:
            released[cursor]=i
        t,p=motion[actual]
        expected,phase,*_=samples[cursor]
        glade.require(t==frame and p['generation']==generation and p['event']=='9537249463941399647'
                      and p['plants']=='22' and int(p['frame'])==cursor and int(p['action'])==expected
                      and abs(float(p['phase'])-phase)<.000002,'wrong motion or pose')
        cursor+=1
        actual+=1
    glade.require(len(motion)==cursor==len(samples) and set(released)=={0,13},'incomplete crossing')
    return ids,released,cues,held,steps


def compare(control,visit):
    a,first,baseline,blocked,quiet=read(control)
    b,second,cues,held,near=read(visit)
    glade.require(a==b and not baseline and not blocked and 'PINE_FOOT ' not in control and
                  visit.count('PINE_FOOT ')==1 and '-PineApproach' in visit,'different route')
    glade.require(cues=={1,2} and held=={0} and second[0]>first[0] and
                  second[13]-second[0]==13,'expected a single approach on the ground')
    glade.require(any(float(q['speed'])>1. and q['cue']=='2' for _,q in near) and
                  min(float(q['range']) for _,q in near)<3. and
                  float(near[second[0]][1]['range'])>5.8,'missing approach or withdrawal')
    glade.require([q['rain'] for _,q in near[:first[0]+1]]==[q['rain'] for _,q in quiet[:first[0]+1]],
                  'different rainfall')
    print('PASS matching 22 plants and two crossings, departure delayed',second[0]-first[0],'ticks')


def interrupt(control,trial,returning=False):
    a,first,_,_,_=read(control)
    b,second,cues,held,rows=read(trial,returning)
    glade.require(a==b and first[0]==second[0] and held=={13} and cues=={1,2},
                  'different community, launch or pause')
    i,j=second[0],second[13]
    arrivals=[k for k,(_,q) in enumerate(rows) if int(q['cue'])]
    glade.require(i<min(arrivals)<i+9 and max(arrivals)<j and
                  all(int(rows[i+n][1]['cursor'])==n for n in range(13)) and
                  j>i+13 and all(q['cursor']=='13' and q['wait']=='1' for _,q in rows[i+13:j]),
                  'interrupted unsupported leap or early release')
    glade.require(float(rows[j][1]['range'])>5.8 and float(rows[j][1]['time'])>=float(rows[j][1]['until'])>0 and
                  trial.count('PINE_FOOT ')==1 and trial.index('PINE_PREVIEW ')<trial.index('PINE_FOOT '),
                  'wrong player departure')
    print('PASS first leap continuous, brace held',j-i-13,'ticks before the second departure')


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('--mode',choices=['Quiet','Approach','Interrupt'],default='Quiet')
    args.add_argument('--check',nargs=2,type=Path,metavar=('QUIET','APPROACH'))
    args.add_argument('--film',action='store_true')
    args.add_argument('--returning',action='store_true')
    a=args.parse_args()
    if a.returning and a.mode!='Interrupt':
        args.error('use Interrupt for a return')
    if a.check:
        first,second=(p.read_text(encoding='utf-8-sig',errors='replace') for p in a.check)
        if a.mode=='Interrupt':
            interrupt(first,second,a.returning)
        else:
            compare(first,second)
    else:
        print(commands(a.mode,a.film,a.returning))

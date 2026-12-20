"""BrushWalk native evidence reader. --fixture exercises the reader in memory
with original source weights rounded to eight bits, never an engine result.
"""
import argparse
from pathlib import Path
import math
import re

import ReplayBrushWalk as study
from ReplayBrushWalk import path, trial, grade, np, require, InstalledRestore

ROW=re.compile(r'WILDS_BRUSH role=(\w+) u=([\d.]+) yaw=([-\d.]+) time=([\d.]+) generation=(\d+) '
               r'vertices=(\d+) ground=([-\d.]+) other=([-\d.]+) origin=([-\d.]+),([-\d.]+),([-\d.]+)(?=\s|$)')
LIP=np.array([*path.LIP,path.plane(*path.LIP)])
OFFSET=11.82*grade.SIZE


def quantize(skin):
    # Independent stress approximation. Normalize exactly to 255,
    # allocating the remainder by largest fractional contribution.
    import copy
    test=copy.copy(skin)
    w=skin.local[:,:,3]
    target=w*255.
    q=np.floor(target).astype(int)
    for row,order in zip(q,np.argsort(q-target),strict=True):
        row[order[:255-sum(row)]]+=1
    require((q.sum(axis=1)==255).all() and not q[w==0].any(),'weight packing')
    scale=np.divide(q/255.,w,out=np.zeros_like(w),where=w>0)
    test.local=(skin.local*scale[:,:,None]).astype(np.float32)
    return test


def clock(rows,anchors,timing,gen,sign):
    start,first,stop,again=timing
    require(len(rows)==len(anchors)>0,'missing native frame')
    unique=set()
    for row,(tick,center) in zip(rows,anchors,strict=True):
        name,phase,yaw,time,generation,count,ground,other,x,y,z=row
        role,u,angle=study.choose(tick-start,first,stop,again,sign)
        error=math.remainder(float(yaw)-math.degrees(angle),360.)
        require(int(generation)==gen and path.tick(time)==tick and int(count) in range(1660,9685),
                'wrong generation, topology or clock')
        unique.add(int(count))
        require(name==role and abs(float(phase)-u)<.0001 and abs(error)<.006,'motion mismatch')
        origin=np.array([float(x),float(y),float(z)])
        require(max(abs(origin-center))<.0052,'duplicated offset or wrong member')
        require(.05<=float(ground)<4. and 1.<=float(other)<=24.,'clearance')
    require(len(unique)==1,'body changed')


def native(data,anchors,timing,generation):
    world=path.only(rf'WILDS_VISIT app=\w+ world=(\w+) key={path.KEY} ',data)
    begin=(f'WILDS_BRUSH begin={generation} key={path.KEY} id={path.MEMBER} '
           f'world={world} event={path.EVENT}')
    end=f'WILDS_BRUSH end={generation} sampled=1 rejected=0'
    matches=list(ROW.finditer(data))
    require(data.count('WILDS_BRUSH ')==len(matches)+2 and matches and data.count(begin)==data.count(end)==1
            and data.index('WILDS_WALK start=')<data.index(begin)<matches[0].start()
            and matches[-1].end()<data.index(end)<data.index('WILDS_COVER end='),'setup or teardown')
    rows=[m.groups() for m in matches]
    sign=-1 if any(r[0]=='PivotLeft' for r in rows) else 1
    clock(rows,anchors,timing,generation,sign)
    return rows,sign



def fixture_protocol(data,rows,anchors,timing,generation,sign):
    # In-memory round trip of the log protocol only. No file or engine claim.
    world=path.only(rf'WILDS_VISIT app=\w+ world=(\w+) key={path.KEY} ',data)
    first=(f'WILDS_BRUSH begin={generation} key={path.KEY} id={path.MEMBER} '
           f'world={world} event={path.EVENT}\n')
    last=f'WILDS_BRUSH end={generation} sampled=1 rejected=0\n'
    messages=''.join('WILDS_BRUSH role=%s u=%.7f yaw=%.5f time=%.6f generation=%d vertices=%d '
                     'ground=%.6f other=%.6f origin=%.4f,%.4f,%.4f\n'%row for row in rows)
    prefix=data.split('WILDS_COVER end=',1)[0]
    example=prefix+first+messages+last+'WILDS_COVER end='
    parsed,actual=native(example,anchors,timing,generation)
    require(actual==sign and len(parsed)==len(rows),'log rounding or sign')
    for change in (example.replace(first,first+first),example.replace(last,''),
                   example.replace(last,'WILDS_BRUSH fallback=asset\n'+last),
                   example.replace(first,first.replace(f'id={path.MEMBER}', 'id=1')),
                   example.replace(first,first.replace(f'world={world}', 'world=0'))):
        try:
            native(change,anchors,timing,generation)
        except (ValueError,AssertionError):
            continue
        raise AssertionError('mixed trial accepted')

def mutations(rows,anchors,timing,generation,sign):
    bad=[rows[:-1],rows[1:]+rows[:1]]
    for i,v in ((0,'Duck'),(1,'.5'),(2,'0.'),(3,'1.'),(4,'99'),(5,'42'),(6,'.049'),(7,'.99'),(10,'1.')):
        first=list(rows[0])
        first[i]=v
        bad.append([tuple(first)]+rows[1:])
    if timing[1] is not None:
        i=timing[2]
        bad.append(rows[:i]+[('LowHold',*rows[i][1:])]+rows[i+1:])
    for broken in bad:
        try:
            clock(broken,anchors,timing,generation,sign)
        except (ValueError,AssertionError):
            continue
        raise AssertionError('incorrect evidence accepted')
    return len(bad)


def walk(data,record,frame,skin,pose,packed,listen=False):
    mode,gen,n=record[:3]
    require(listen==('WILDS_LISTEN ' in data) and not (listen and packed is not None),'wrong pose control')
    if listen:
        import BrushListen
        heard=BrushListen.check(data,mode,gen,ROW.findall(data))
    proof=InstalledRestore.evidence(data,gen,mode=='Withdraw')
    require(proof[2]=='219108','support changed')
    trace=data.split(f'WILDS_WALK start={path.KEY} ')[1].split('WILDS_WALK stop=pass')[0]
    timing=study.schedule(trace,mode,gen)
    samples=re.findall(rf'WILDS_PATH kind=5 id={path.MEMBER} time=([\d.]+) '
                       r'xyz=([-\d.]+),([-\d.]+),([-\d.]+) valid=1 ',trace)
    anchors=[(path.tick(t),np.array([float(x),float(y),float(z)-OFFSET])) for t,x,y,z in samples
             if path.tick(t)>=timing[0]]
    require(len(anchors)==n,'incomplete trajectory')
    margin=trial.envelope(frame)
    if packed is None:
        rows,sign=native(data,anchors,timing,gen)
        signs=(sign,)
    else:
        require('WILDS_BRUSH ' not in data,'fixture requires unmodified controls')
        signs=(1,-1) if timing[1] is not None else (1,)
    for sign in signs:
        if packed is not None:
            rows=[]
        floor=other=100.
        worst=0.
        reference=100.
        for i,(tick,origin) in enumerate(anchors):
            name,u,yaw=study.choose(tick-timing[0],*timing[1:],sign)
            rotation=trial.yaw(yaw)@frame[0]
            bones=pose(name,u)
            if listen and name=='LowHold':
                bones=BrushListen.articulate(bones,heard[rows[i][3]])
            expected=margin(skin.vertices(bones)@rotation+origin-LIP)
            reference=min(reference,expected[0])
            if packed is not None:
                actual=margin(packed.vertices(bones)@rotation+origin-LIP)
                g,edge=actual[0],min(actual[1:])
                rows.append((name,u,math.degrees(yaw),tick/24.,gen,1660,g,edge,*origin))
            else:
                g,edge=map(float,rows[i][6:8])
            worst=max(worst,abs(expected[0]-g),abs(min(expected[1:])-edge))
            floor=min(floor,g)
            other=min(other,edge)
        require(worst<=.085,'native clearance differs by over .85 mm')
        if packed is not None:
            clock(rows,anchors,timing,gen,sign)
            fixture_protocol(data,rows,anchors,timing,gen,sign)
            rejected=5+mutations(rows,anchors,timing,gen,sign)
            print('simulated 8-bit weights, rejected',rejected)
        print(mode,gen,sign,n,'reference floor, tested floor, other, max margin difference mm',
              *[round(10.*v,6) for v in (reference,floor,other,worst)])


def main(args):
    profile=Path(args.profile).resolve(strict=True)
    require(__debug__ and profile.name.startswith('BookRoute-') and profile.parent.name=='Tests',
            'private profile only')
    digest=InstalledRestore.ShelterRestore.cove().snapshot(profile)
    texts=[Path(p).read_text(errors='replace') for p in (args.first,args.restart)]
    InstalledRestore.verify(*texts,args.stamp,digest,profile,args.root_bark)
    frame=grade.support(Path(args.offers),Path(args.terrain))
    _,skin,_,pose=trial.unpack()
    packed=quantize(skin) if args.fixture else None
    visits=[]
    for text in texts:
        areas=text.split('VALLEY_GENESIS recipe=8')
        require('WILDS_LISTEN ' not in areas[0] and 'WILDS_BRUSH ' not in areas[0],'unowned trial')
        for data,record in zip(areas[1:],path.check(text),strict=True):
            walk(data,record,frame,skin,pose,packed,args.listen)
            visits.append(record)
    require(len(visits)==3 and visits[1][2]==visits[2][2],'restore count')
    print('PASS', 'isolated weight and reader fixture' if args.fixture else 'native logged samples',
          sum(row[2] for row in visits))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument('--fixture',action='store_true')
    mode.add_argument('--root-bark',action='store_true',help='require installed surface 7901 on both processes')
    parser.add_argument('--listen',action='store_true')
    for key in ('offers','terrain','profile','stamp','first','restart'):
        parser.add_argument(key)
    main(parser.parse_args())

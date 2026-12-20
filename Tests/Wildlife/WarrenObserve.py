"""Read the optional WarrenObserve evidence after the 3303 paired walk.

--fixture consumes the unmodified earlier G/H control and builds invented
query records in memory to exercise rejection. It cannot certify a sighting.
"""
import argparse
from pathlib import Path
import re
import math
import InstalledRestore as prior
import Trace454 as trace

KEY,MEMBER=trace.KEY,trace.MEMBER
ORDER=('approach','roof','away','return')
TAG='WILDS_WITNESS '
FRAME=r'\[\s*(\d+)\]LogTemp: Display: '
POINT=r'X=(-?[\d.]+) Y=(-?[\d.]+) Z=(-?[\d.]+)'
ROW=re.compile(FRAME+TAG+rf'view=(\w+) key={KEY} generation=(\d+) world=([A-F0-9]{{32}}) '
               rf'serial=(\d+) id={MEMBER} t=([\d.]+) eye='+POINT+
               r' radius=([\d.]+) error=([\d.]+) range=([\d.]+) dot=(-?[\d.]+) '
               r'miss=([\d.]+) gate=(\d) centre=(\d) actual=(\d)(?=\r?$)',re.M)


def check(ok,why):
    if not ok:
        raise ValueError(why)


def one(pattern,text):
    rows=list(re.finditer(pattern,text))
    check(len(rows)==1,pattern)
    return rows[0]


def anchors(area):
    world=one(rf'WILDS_VISIT app=\w+ world=(\w+) key={KEY} member={MEMBER} ',area)[1]
    g=one(rf'WILDS_WALK start={KEY} mode=(?:Interrupt|Withdraw) generation=(\d+) ',area)[1]
    limit=one(rf'WILDS_WALK event=guarded key={KEY} generation={g} ',area).start()
    # A frame counter can wrap, so require the sample between the named
    # view and the next view in this visit as well as the same printed frame.
    starts=[]
    for label in ORDER:
        token='WILDS_UNSEEN' if label=='away' else 'WILDS_SCREEN view='+label
        pattern=FRAME+token+rf' key={KEY} generation={g} '
        pattern+=r'dot=(-?[\d.]+) held=' if label=='away' else r'.*? eye='+POINT+' feet='
        starts.append(one(pattern,area))
    for label,eye,end in zip(ORDER,starts,[m.start() for m in starts[1:]]+[limit],strict=True):
        section=area[eye.start():end]
        path=re.search(FRAME+rf'WILDS_PATH kind=5 id={MEMBER} time=([\d.]+) xyz=([-\d.,]+) '
                       r'valid=1 effort=0\.000',section)
        check(path and eye[1]==path[1] and eye.end()<eye.start()+path.start(),'stale path')
        yield world,g,label,eye,section,path


def verify(area):
    check(area.count(TAG)==4,'extra or missing observation')
    serial=None
    first=None
    last=0.
    for world,g,label,eye,section,path in anchors(area):
        m=ROW.search(section)
        check(m and path.end()<m.start() and m.groups()[:4]==(eye[1],label,g,world),'wrong eye or identity')
        check(int(m[5])>0 and serial in (None,m[5]),'presentation changed')
        serial=m[5]
        t=float(m[6])
        check(last<t and abs(t-float(path[2]))<.00001,'clock')
        last=t
        xyz=tuple(map(float,path[3].split(',')))
        first=first or xyz
        check(len(xyz)==3 and math.dist(first,xyz)<.03 and
              abs(trace.station(*xyz[:2])-trace.INSIDE)<.03 and
              abs(xyz[2]-trace.plane(*xyz[:2])-trace.PIVOT)<.03,'lost registered position')
        loc=tuple(map(float,m.groups()[6:9]))
        radius,error,distance,dot,miss=map(float,m.groups()[9:14])
        gate,centre,actual=map(int,m.groups()[14:])
        check(abs(radius-12.71)<.001 and error<=.05 and abs(dot)<=1. and
              80.<distance<600. and abs((miss/distance)**2+dot**2-1.)<.00001,'wrong proxy or bearing')
        check(gate==int(label!='approach') and centre==1-gate,'wrong blocker or direct observation')
        if label=='away':
            check(dot<-.39 and abs(dot-float(eye[2]))<.01,'observer still facing chamber')
        else:
            check(math.dist(loc,tuple(map(float,eye.groups()[1:])))<.01,'different cached eye')
        if label in ('roof','return'):
            check(dot>.96 and miss<radius-.01,'could have missed on aim alone')
        check(abs(miss-radius)>.01,'edge of proxy')
        aimed=dot>0 and miss<radius
        check((actual in (0,2) if not aimed else actual==centre),'actual look disagrees with sightline')
        yield label,int(aimed),actual


def exercise(area):
    check(TAG not in area,'use earlier unmodified controls only')
    area=area[:area.index('WILDS_WALK event=guarded ')+120]
    injected=area
    for world,g,label,eye,section,path in anchors(area):
        covering=label!='approach'
        dot=float(eye[2]) if label=='away' else 1.
        loc='X=-61.000 Y=6.000 Z=158.000' if label=='away' else 'X=%s Y=%s Z=%s'%eye.groups()[1:]
        distance=185. if covering else 500.
        miss=distance*math.sqrt(1.-dot**2)
        line=(f'[{eye[1]}]LogTemp: Display: {TAG}view={label} key={KEY} generation={g} world={world} '
              f'serial=5 id={MEMBER} t={path[2]} eye={loc} radius=12.7100 error=0.00000 '
              f'range={distance:.4f} dot={dot:.6f} miss={miss:.4f} gate={int(covering)} '
              f'centre={int(not covering)} actual={int(not covering)}')
        injected=injected.replace(section,section[:path.end()]+'\n'+line+section[path.end():],1)
    def read(data):
        return list(verify(data))
    read(injected)
    # Aim away from the aperture while it is geometrically open.
    read(injected.replace('dot=1.000000 miss=0.0000 gate=0 centre=1 actual=1',
                          'dot=0.800000 miss=300.0000 gate=0 centre=1 actual=0'))
    rejected=0
    for src,dst in ((TAG,''),('serial=5','serial=9'),('radius=12.7100','radius=21.0'),
                    ('error=0.00000','error=1.0'),('gate=1','gate=2'),('gate=1','gate=0'),
                    ('centre=0','centre=1'),('actual=0','actual=1'),('actual=1','actual=0'),
                    ('gate=0','gate=1'),('dot=1.000000','dot=0.500000'),
                    ('gate=1 centre=0 actual=0','gate=1 centre=0 actual=2'),
                    ('miss=0.0000 gate=1','miss=30.0000 gate=1'),
                    (TAG+'view=away',TAG+'view=return'),('serial=5 id=2','serial=5 id=3'),
                    (' t='+ROW.search(injected)[6]+' eye=',' t=0.0 eye='),
                    ('serial=5','serial=0'),('world='+world+' serial','world='+'A'*32+' serial'),
                    ('eye='+re.search(TAG+r'.*?eye=(X=[^ ]+)',injected)[1]+' Y=','eye=X=99.0 Y=')):
        # Only mutate the query receipt. The recorded controls stay intact.
        row=next(m for m in ROW.finditer(injected) if src in m[0])
        try:
            read(injected[:row.start()]+row[0].replace(src,dst,1)+injected[row.end():])
        except ValueError:
            rejected+=1
        else:
            raise AssertionError(src)
    return rejected


def main(args):
    profile=args.profile.resolve(strict=True)
    check(__debug__ and profile.name.startswith('BookRoute-') and profile.parent.name=='Tests','profile')
    digest=prior.ShelterRestore.cove().snapshot(profile)
    logs=[file.read_text(errors='replace') for file in (args.first,args.restart)]
    prior.verify(*logs,args.stamp,digest,profile,args.root_bark)
    misses=0
    for text,total in zip(logs,(2,1)):
        flags=one(r'LogInit: Command Line: ([^\r\n]+)',text)[1].lower().split()
        check(('-warrenobserve' in flags)!=args.fixture,'observer mode')
        check(len(trace.check(text))==total,'wrong path count')
        pre,*areas=text.split('VALLEY_GENESIS recipe=8')
        check(TAG not in pre and len(areas)==total,'unrelated data')
        for area in areas:
            if args.fixture:
                misses+=exercise(area)
            else:
                print('view, aimed, observed (0 none, 1 rabbit, 2 other)',list(verify(area)))
    if args.fixture:
        print('PASS in-memory observation reader only, rejected',misses)
    else:
        print('PASS paired native subject queries. No UI, optical or multiplayer claim.')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument('--fixture',action='store_true')
    mode.add_argument('--root-bark',action='store_true',help='require installed surface 7901 on both processes')
    parser.add_argument('profile',type=Path)
    parser.add_argument('stamp')
    parser.add_argument('first',type=Path)
    parser.add_argument('restart',type=Path)
    main(parser.parse_args())

"""Read BrushArrival on the real route, or --fixture for original G/H."""
import argparse
from pathlib import Path
import math
import re
import BrushArrival as run
from BrushArrival import require, np, tr
import BrushFit as fit

ROW=re.compile(r'WILDS_RUN leg=(\d) generation=(\d+) time=([\d.]+) phase=([\d.]+) yaw=([-\d.]+) '
               r'listen=([\d.]+) vertices=(\d+) slack=([\d.]+) loaded=(\d) slip=([\d.]+) '
               r'ground=([\d.]+) other=([\d.]+) origin=([-\d.]+),([-\d.]+),([-\d.]+)(?=\s|$)')
FLOOR=re.compile(r'WILDS_RUN_FLOOR generation=(\d+) east=219108 west=(\d+) samples=5 error=([\d.]+)(?=\s|$)')
READY=.15+.09*((tr.FeedingMarks.mix(tr.KEY+721)>>8)/16777216.)


def trace(area):
    # The previous grazing leg fixes the departure yaw. Check all observed
    # choices rather than assuming an approach in the direction of travel.
    x,y,b,c=map(float,tr.only(rf'WILDS_BOUND key={tr.KEY} serial=3 clock=[\d.]+ escape=0 '
                              r'x=[-\d.]+ y=[-\d.]+ ax=([-\d.]+) ay=([-\d.]+) bx=([-\d.]+) by=([-\d.]+)',area))
    require(math.dist((x,y),run.P)<.02 and math.dist((b,c),run.A)<.02,'different starting yaw')
    tag=rf'WILDS_WARREN key={tr.KEY} id={tr.EVENT} '
    fold=tr.tick(tr.only(tag+r'phase=2 clock=([\d.]+) ',area))
    point=r'X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)'
    legs=re.findall(tag+r'phase=1 clock=([\d.]+) from='+point+' to='+point+
                    r' listen=([\d.]+) grazing=0',area)
    require(len(legs)==2,'different bounds')
    for i,leg in enumerate(legs):
        for start,xyz in enumerate((leg[1:4],leg[4:7])):
            xy=(run.A,run.B,run.C)[i+start]
            require(math.dist(tuple(map(float,xyz)),(*xy,run.floor(*xy)))<.01,'moved endpoint')
    first,second=[tr.tick(leg[0]) for leg in legs]
    hold=READY if float(legs[0][7])>0. else 0.
    require(abs(float(legs[0][7])-hold)<.00051 and float(legs[1][7])==0. and
            6.<second-first-hold*24.<10. and 7<=fold-second<=9,'unmeasured leg clock')
    path=area.split(f'WILDS_WALK start={tr.KEY} ')[1].split('WILDS_WALK stop=pass')[0]
    positions={}
    for t,x,y,z,effort in re.findall(rf'WILDS_PATH kind=5 id={tr.MEMBER} time=([\d.]+) '
                                    r'xyz=([-\d.]+),([-\d.]+),([-\d.]+) valid=1 effort=([\d.]+)',path):
        tick=tr.tick(t)
        if tick>=fold:continue
        require(tick not in positions,'duplicate anchor')
        step=0 if tick<first else (1 if tick<second else 2)
        age=(tick-(second if step==2 else first))/24.-(hold if step==1 else 0.)
        phase=min(1.,max(0.,age/.26))
        root=np.array((float(x),float(y),float(z)-fit.OFFSET))
        hear=math.sin(math.pi*min(1.,-age/READY))**2 if step==1 and age<0. else 0.
        require(abs(float(effort)-4.*phase*(1.-phase))<.00065,'wrong lift')
        require(max(abs(root-run.here(int(step==2),phase)))<.013,'host path mismatch')
        positions[tick]=step,phase,hear,root
    require(positions and min(positions)<=first-3 and list(positions)==list(range(min(positions),fold)),
            'incomplete original flight')
    return positions,first,fold


def expected(positions,body,pose,gen):
    result=[]
    for tick,(step,t,listen,root) in positions.items():
        k=int(step==2)
        frame,slack=run.adjust(k,t,pose(t))
        if listen:frame=run.cue(frame,listen)
        basis=run.basis(k,t)
        cloud=body.vertices(frame)@basis+root
        ground,edge=run.envelope(cloud,root)
        yaw=run.w.ANGLE if k else run.prior+(run.w.ANGLE-run.prior)*run.w.run['ramp'](0.,.15,t*.26)
        loaded=sum(run.lock(paw,t)[1]==1. for paw in run.w.run['FEET'])
        result.append((step,gen,tick/24.,t,math.degrees(yaw),listen,1660,slack,loaded,0.,ground,edge,*root))
    return result


def compare(data,reference,first,fold):
    matches=list(ROW.finditer(data))
    require(matches and len(matches)==data.count('WILDS_RUN ') and
            data.count('WILDS_RUN_FLOOR ')==1 and 'WILDS_BRUSH fallback=' not in data,'row loss')
    proof=FLOOR.search(data)
    require(proof and int(proof[1])==reference[0][1] and int(proof[2])!=219108 and
            float(proof[3])<=.005 and proof.end()<matches[0].start(),'unverified neighbouring face')
    start=tr.tick(matches[0][3])
    require(tr.tick(reference[0][2])<=start<=first-3 and len(matches)==fold-start,'late handoff')
    next_pose=fit.ROW.search(data)
    require(next_pose and next_pose[1]=='EnterFold' and tr.tick(next_pose[4])==fold and
            matches[-1].end()<next_pose.start() and int(next_pose[5])==reference[0][1],
            'no continuous handoff')
    for m,row in zip(matches,reference[-len(matches):],strict=True):
        v=list(map(float,m.groups()))
        require(int(v[0])==row[0] and int(v[1])==row[1] and tr.tick(v[2])==tr.tick(row[2]) and
                abs(v[3]-row[3])<.0001 and abs(math.remainder(v[4]-row[4],360.))<.025 and
                abs(v[5]-row[5])<.001,'wrong live leg')
        require(int(v[6])==int(next_pose[6]) and 1660<=v[6]<=9684 and
                max(abs(a-b) for a,b in zip(row[12:],v[12:]))<.0052,'changed body or root')
        require(v[7]>.1 and abs(v[7]-row[7])<.1 and v[8]==row[8] and v[9]<=.025 and
                (v[8] or v[9]==0.),'missed, sliding or unreachable foot')
        require(v[10]>=.05 and v[11]>=1. and abs(v[10]-row[10])<=.085 and
                abs(v[11]-row[11])<=.085,'unqualified contact')


def controls(ref,first,fold):
    gen=ref[0][1]
    ground=f'WILDS_RUN_FLOOR generation={gen} east=219108 west=3 samples=5 error=.001\n'
    rows=['WILDS_RUN leg=%d generation=%d time=%.6f phase=%.7f yaw=%.5f listen=%.6f vertices=%d '
          'slack=%.6f loaded=%d slip=%.6f ground=%.6f other=%.6f origin=%.4f,%.4f,%.4f\n'%row for row in ref]
    fold_row=(f'WILDS_BRUSH role=EnterFold u=0 yaw=22.78144 time={fold/24.:.6f} generation={gen} '
              'vertices=1660 ground=.14 other=1.5 origin=1,2,3\n')
    log=ground+''.join(rows)+fold_row
    compare(log,ref,first,fold)
    bad=[log.replace(ground,''),log.replace('west=3','west=219108'),log.replace('error=.001','error=.006'),
         log.replace(rows[0],''.join(rows[:2])),log.replace(rows[3],''),log.replace(fold_row,''),
         log.replace('EnterFold','Bound'),log.replace(rows[-1],rows[0]),log.replace('leg=2','leg=0'),
         log.replace('slip=0.000000','slip=0.026000'),log.replace('loaded=4','loaded=2'),
         log.replace(f'generation={gen} time','generation=0 time',1),
         log.replace('vertices=1660','vertices=1978',1),
         log.replace('phase=0.0000000','phase=0.1000000',1),
         log.replace('listen=0.000000','listen=0.200000',1),
         re.sub('ground=[0-9.]+','ground=.01',log,count=1),
         re.sub('origin=[^,]+','origin=0',log,count=1),re.sub('yaw=[^ ]+','yaw=0',log,count=1),
         ground+''.join(rows[first-tr.tick(ref[0][2])-2:])+fold_row]
    for text in bad:
        try:compare(text,ref,first,fold)
        except (AssertionError,ValueError):continue
        raise AssertionError('corrupt run-in passed')
    return len(bad)


def main(args):
    profile=args.profile.resolve(strict=True)
    require(__debug__ and profile.name.startswith('BookRoute-') and profile.parent.name=='Tests','profile')
    digest=fit.InstalledRestore.ShelterRestore.cove().snapshot(profile)
    texts=[p.read_text(errors='replace') for p in (args.first,args.restart)]
    fit.InstalledRestore.verify(*texts,args.stamp,digest,profile,args.root_bark)
    body,pose=run.decode(args.offers,args.terrain,args.glb)
    if args.contacts:run.sweep(body,pose)
    prior=reject=0
    for text in texts:
        flags=tr.only(r'LogInit: Command Line: ([^\r\n]+)',text).lower().split()
        require(('-warrenapproach' in flags)!=args.fixture and
                ('-warrenrig' in flags)!=args.fixture,'wrong run')
        pre,*areas=text.split('VALLEY_GENESIS recipe=8')
        require('WILDS_RUN' not in pre,'unowned visit')
        for area,(mode,gen,*_) in zip(areas,tr.check(text),strict=True):
            positions,first,fold=trace(area)
            ref=expected(positions,body,pose,int(gen))
            if args.fixture:
                require('WILDS_RUN' not in area and 'WILDS_BRUSH ' not in area,'expected original controls')
                reject+=controls(ref,first,fold)
            else:
                compare(area,ref,first,fold)
            prior+=len(ref)
            print(mode,gen,len(ref),'anchors, peak listen',round(max(x[5] for x in ref),4),
                  'source floor / edge mm',*(round(10.*min(x[i] for x in ref),5) for i in (10,11)))
    print('PASS',prior,'recorded anchors',('in-memory negatives '+str(reject)) if args.fixture
          else 'native approach. Require separate BrushFit verification.')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument('--fixture',action='store_true')
    mode.add_argument('--root-bark',action='store_true',help='require installed surface 7901 on both processes')
    parser.add_argument('--contacts',action='store_true')
    for name in ('glb','offers','terrain','profile','stamp','first','restart'):
        parser.add_argument(name,type=str if name=='stamp' else Path)
    main(parser.parse_args())

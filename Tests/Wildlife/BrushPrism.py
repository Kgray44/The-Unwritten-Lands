"""Rotation-independent V10 clearance bound for the original BrushBody study.

Check against the V6 retained arch box and all level-body capsules. Intended
only for the low, centred leg and clips, never a live authorization.
"""
import csv
from math import acos, dist, hypot, sin, sqrt
from pathlib import Path
import runpy
import sys

arch=runpy.run_path(str(Path(__file__).with_name('BrushArch.py')))
study=arch['study']
require=study['require']
PIVOT=11.82  # WildMotion.h, cm above feet before scale
TOL=.1       # cc2a71f3, maximum lateral error cm
MIN_UP=1./hypot(1.,.23)


def sweep(model,doc,data):
    """Bound motion to the nearer key by rotating one ancestor at a time.

    For each potentially weighted joint, upper-bound distance to every ancestor
    by summing link lengths. Changes of ancestor orientation cannot increase
    this distance. A convex blend of skinned points moves no farther than its
    worst contributing joint. All exported tracks are local rotation only.
    """
    reach={}
    for at,_,weights in model.points:
        require(min(weights.values())>=0 and abs(sum(weights.values())-1.)<1.e-6,'weights')
        for k in weights:
            reach[k]=max(reach.get(k,0.),dist(at,model.bind[k]))
    result={}
    for clip in doc['animations']:
        turns={}
        for channel in clip['channels']:
            target=channel['target']
            name=doc['nodes'][target['node']]['name']
            sampler=clip['samplers'][channel['sampler']]
            require(target['path']=='rotation' and sampler['interpolation']=='LINEAR','unexpected motion')
            rows=study['rig']['vectors'](doc,data,sampler['output'])
            require(len(rows)==25 and all(abs(hypot(*q)-1.)<1.e-6 for q in rows),'invalid keys')
            angle=max(2.*acos(min(1.,abs(study['rig']['dot'](a,b))/(hypot(*a)*hypot(*b))))
                      for a,b in zip(rows,rows[1:]))
            turns[name]=2.*sin(angle/4.)
        extra=0.
        for k,length in reach.items():
            margin=0.
            while k:
                margin+=length*turns.get(k,0.)
                parent=model.parent[k]
                if parent:
                    length+=dist(model.bind[parent],model.bind[k])
                k=parent
            extra=max(extra,margin)
        result[clip['name']]=extra
    return result


def measure():
    radii={}
    def collect(name,frame):
        radii[name]=max(radii.get(name,0.),max(hypot(x,y,z-PIVOT) for x,y,z in frame))
    m,_=study['controls'](capture=collect)
    raw=study['rabbit']['study'](m)
    n=int.from_bytes(raw[12:16],'little')
    doc=study['stage']['json'].loads(raw[20:20+n])
    extra=sweep(m,doc,memoryview(raw)[28+n:])
    # Extra 0.01 cm for packed float transform roundoff. No tolerance for
    # additional compression, retargeting, IK, material displacement or fur.
    total={k:radii[k]+extra[k]+.01 for k in radii}
    for key in radii:
        print(key,'key radius cm',round(radii[key],5),'with between-key bound cm',round(total[key],5))
    return max(total.values())


def bounds(key,radius,wood,fx,sy,side=TOL,lift=1.56):
    size=study['scale'](key)
    r=radius*size
    # Use only scalar projections of the body's unrotated centre.
    # Rigid orientation, including pitch, roll and yaw, leaves r unchanged.
    height=PIVOT*size+.12+lift+1.8
    f,s=sqrt(1.-fx*fx),sqrt(1.-sy*sy)
    u=sqrt(1.-f*f-s*s)
    require(u>=MIN_UP-1.e-8,'outside terrain assumption')
    x=r+f*height+side*f*s/(u*fx)
    y=r+s*height+side*fx/u
    box=((-63./fx-x,52./fx+x),(-y,y),
         ((PIVOT*size+.12-1.8)*u-r,height*u+r))
    # Wood starts at -10. The local prism guarantee starts at -70.
    margin=min(87.-box[0][1],24.-y,25.+box[2][0],50.-box[2][1])
    return margin,arch['gap'](box,wood)


def frames(folder,offers):
    # Same three projected spoil discs used by V6 d8110e14. Match retained
    # event and key rather than relying on enumeration order.
    with offers.open(newline='',encoding='utf-8-sig') as src:
        data=list(csv.DictReader(src))
    for key in study['keys']:
        row,=[r for r in data if int(r['Key'])==key]
        label='Ridge' if key==2388174875 else 'Wildwood'
        require(row['Name']==label,'destination')
        path=folder/('Ridge-FreshClaims.txt' if label=='Ridge' else 'Wildwood-LiveClaims.txt')
        rows=[s.split() for s in path.read_text().splitlines()[1:]]
        selected=[r for r in rows if r[0]==row['Id'] and r[1:3]==['454','24']]
        require(len(selected)==24 and sorted(int(r[3]) for r in selected)==list(range(24)),'claim coverage')
        a,b,c=[tuple(map(float,r[4:6])) for r in sorted(selected,key=lambda r:int(r[3]))[-3:]]
        fx,sy=dist(a,c)/.26,dist(a,b)/.90
        dot=sum((x-y)*(x-z) for x,y,z in zip(a,b,c))/(.26*.90)
        require(abs(abs(dot)-sqrt((1.-fx*fx)*(1.-sy*sy)))<1.e-8,'frame')
        yield key,fx,sy


def verify(folder,offers):
    wood=arch['capsules'](Path(__file__).resolve().parents[2])
    radius=measure()
    wide=[]
    for key,fx,sy in frames(folder,offers):
        margin,gap=bounds(key,radius,wood,fx,sy)
        fail,_=bounds(key,radius,wood,fx,sy,side=7.)
        print(key,'all-angle prism mm',round(margin*10.,3),'capsule mm',round(gap*10.,3),
              'wide stress mm',round(fail*10.,3))
        require(margin>0. and gap>0.,'uncertain clearance')
        wide.append(fail)
    require(len(wide)==4 and min(wide)<0.,'insensitive to wide approach')


if __name__=='__main__':
    verify(Path(sys.argv[1]),Path(sys.argv[2]))

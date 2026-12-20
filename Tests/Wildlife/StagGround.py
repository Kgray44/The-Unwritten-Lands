"""Offline Coastal stance study. Real glade samples with staged rest skin."""
import hashlib
import json
import math
from pathlib import Path
import re
import runpy
import struct
import sys

HERE=Path(__file__).resolve().parent
base=runpy.run_path(str(HERE/'StagImport.py'))
require=base['check']
SCALE=.752579
PIVOT=(15.71584,-30.99121,.01977)
SOLES=((22.78343,27.43462,.42678),(-5.46902,39.57490,.27240),
       (35.92020,-73.82790,.55310),(-4.73920,-48.07367,.39871))


def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def mul(p,t):return tuple(t*x for x in p)
def unit(a):return mul(a,1./math.hypot(*a))
def dot(a,b):return sum(x*y for x,y in zip(a,b))


def arc(a,b):
    x,y,z=unit(a)
    i,j,k=unit(b)
    return unit((y*k-z*j,z*i-x*k,x*j-y*i,1+x*i+y*j+z*k))


def quiet(path):
    require(path.stat().st_size==base['SIZE'],'source length')
    data=path.read_bytes()
    require(hashlib.sha256(data).hexdigest()==base['DIGEST'],'source identity')
    n=int.from_bytes(data[12:16],'little')
    doc=json.loads(data[20:20+n])
    bind=next(base['samples'](doc,memoryview(data)[28+n:]))
    roots={dst['target']['node'] for clip in doc['animations']
           if clip['name'] in ('Coastal_Rest','Coastal_Watch','Coastal_Browse') for dst in clip['channels']}
    parents={j:i for i,node in enumerate(doc['nodes']) for j in node.get('children',[])}
    poses=[]
    for toe,heel in zip((0,6,30,35),SOLES):
        i=toe
        chain=[]
        while i in parents:
            require(i not in roots,'moving rest limb')
            chain.append(bind[base['key'](doc['nodes'][i]['name'])])
            i=parents[i]
        # Upper, lower, hock, foot, and weighted sole. Both sole
        # influences share a rigid transform in all three quiet clips.
        poses.append((chain[4],chain[3],chain[2],chain[1],heel))
    return poses


def solve(leg,displacement):
    a,b,c,d,sole=leg
    goal=add(d,displacement)
    ab,bd=math.dist(a,b),math.dist(b,d)
    length=math.dist(a,goal)
    if length>=ab+bd-.01 or length<=abs(ab-bd)+.01:return None
    axis=unit(sub(goal,a))
    pole=sub(sub(b,a),mul(axis,dot(sub(b,a),axis)))
    if math.hypot(*pole)<.25:return None
    along=(ab*ab+length*length-bd*bd)/(2.*length)
    raised=add(a,add(mul(axis,along),mul(unit(pole),math.sqrt(max(0.,ab*ab-along*along)))))
    q=arc(sub(b,a),sub(raised,a))
    r=arc(sub(d,b),sub(goal,raised))
    max_turn=2.*math.degrees(math.acos(min(q[-1],r[-1],1.)))
    if max_turn>32.:return None
    # Compose the corrected links independently and counter-rotate the
    # terminal foot to restore the original component-space orientation.
    rotate=base['rotate']
    b1=add(a,rotate(q,sub(b,a)))
    c1=add(b1,rotate(r,sub(c,b)))
    d1=add(c1,rotate(r,sub(d,c)))
    end=add(d1,sub(sole,d))
    fitted=(a,b1,c1,d1,end)
    require(all(abs(math.dist(*leg[i:i+2])-math.dist(*fitted[i:i+2]))<1.e-7 for i in range(4))
            and math.dist(d1,goal)<1.e-7,'changed link or missed ankle')
    return end,max_turn


def terrain(path):
    raw=path.read_bytes()
    require(hashlib.sha256(raw).hexdigest()=='eaaeac7e0dd18def7606ebf02050ec684e6252afc6e0719abda51415b02af752','bed')
    cm=struct.unpack('<66049i',raw)
    def height(x,y):
        u,v=(x+51200.)/400.,(y+51200.)/400.
        s,t=u%1,v%1
        k=int(v)*257+int(u)
        return abs(1-s-t)*cm[k+258*(s+t>1.)]+min(s,1-t)*cm[k+1]+min(t,1-s)*cm[k+257]
    return height


def route(log,h):
    text=log.read_text(errors='replace')
    rows=[tuple(map(float,m)) for m in re.findall(
        r'WILDS_PATH kind=8 id=2830876376 time=([\d.]+) xyz=([-\d.]+),([-\d.]+),([-\d.]+) valid=1 effort=([\d.]+)',text)]
    require(len(rows)==989,'wrong visit')
    # At rest the recorded centre is 74 cm above the bed. Infer the
    # settled heading from the preceding straight displacement.
    sites=[]
    for t,x,y,z,e in rows:
        if e:continue
        require(abs(h(x,y)+74.-z)<.012,'different floor')
        if sites and sites[-1][0]==(x,y):continue
        old=sites[-1][0] if sites else (4437.426,123.261)
        sites.append(((x,y),math.atan2(y-old[1],x-old[0])))
    require(len(sites)==13,'wrong stop count')
    return sites


def response(pos,heading,h,legs):
    x,y=pos
    co,si=math.cos(heading),math.sin(heading)
    def bed(f,r):return h(x+co*f-si*r,y+si*f+co*r)
    center=bed(0.,0.)
    pitch=math.atan2(bed(38.,0.)-bed(-38.,0.),76.)
    roll=-math.atan2(bed(0.,21.)-bed(0.,-21.),42.)
    require(abs(pitch)<math.radians(16.) and abs(math.tan(roll)*42.)<=12.,'pose guard')
    sr,cr=math.sin(roll),math.cos(roll)
    sp,cp=math.sin(pitch),math.cos(pitch)
    def oriented(sole):
        x,y,z=mul(sub(sole,PIVOT),SCALE)
        return cp*y+sp*(-sr*x-cr*z),-cr*x+sr*z,sp*y+cp*(sr*x+cr*z)
    results=[]
    for leg in legs:
        f,r,z=oriented(leg[-1])
        gap=center+z-bed(f,r)
        # Component-space direction of world up, including the authored
        # minus 90 degree yaw correction and the trial scale.
        lift=min(6.,max(0.,.05-gap))
        result=solve(leg,mul((cp*sr,sp,cp*cr),lift/SCALE)) if lift>.0001 else (leg[-1],0.)
        end,turn=result or (leg[-1],0.)
        f1,r1,z1=oriented(end)
        require(math.hypot(f1-f,r1-r)<1.e-7,'horizontal slip')
        results.append((gap,center+z1-bed(f1,r1),turn))
    return results


def test(source,bed,log):
    legs=quiet(source)
    h=terrain(bed)
    sites=route(log,h)
    for name,offsets in (('route',(0.,)),('alternate',(.35,-.61,1.39,-2.43,2.87))):
        gaps=[foot for p,a in sites for yaw in offsets for foot in response(p,a+yaw,h,legs)]
        require(len(gaps)==52*len(offsets) and min(a for a,b,t in gaps)<-5. and
                min(b for a,b,t in gaps)>.0499 and max(t for a,b,t in gaps)<19. and
                all(abs(max(.05,a)-b)<.0001 for a,b,t in gaps),'unexpected contact')
        print(name,len(gaps),'old minimum, new minimum, max turn, old above, new above, uncorrected')
        print(min(a for a,b,t in gaps),min(b for a,b,t in gaps),max(t for a,b,t in gaps),
              max(a for a,b,t in gaps),max(b for a,b,t in gaps),sum(a==b<0 for a,b,t in gaps))


    for leg in legs:
        require(solve(leg,(300.,0.,0.)) is None,'stretched leg')
    straight=[(0.,0.,z) for z in (75.,45.,24.,10.,0.)]
    require(solve(straight,(0.,0.,6.)) is None,'singular pole')
    require(solve(legs[0],(0.,0.,36.)) is None,'extreme turn')
    native_controls()


def audit(text,member):
    # Each accepted preview frame emits four consecutive limbs, then
    # the leader sample. Only full travel can omit the correction.
    def fields(line):return dict(re.findall(r'(\w+)=([^\s]+)',line))
    pending=[]
    poses=0
    maximum=0.
    for line in text.splitlines():
        if 'WILDS_HOOF ' in line:
            require('rejected=' not in line,'fitting declined')
            d=fields(line)
            if d['member']==member:
                require(d['limb']==str(len(pending)) and len(pending)<4,'limb order')
                pending.append(d)
        if 'WILDS_COASTAL ' not in line:continue
        d=fields(line)
        if d['member']!=member:continue
        require(d['preview']=='1','preview gate')
        weight=float(d['travel'])
        require(0.<=weight<=1.,'travel')
        if weight==1. and not pending:continue
        require(len(pending)==4,'missing hoof')
        for foot in pending:
            require(foot['t']==d['t'],'different pose')
            gap,lift,turn=[float(foot[n]) for n in ('gap','lift','turn')]
            expected=min(6.,max(0.,.05-gap))*(1.-weight)
            require(math.isfinite(gap) and abs(lift-expected)<.00006 and 0.<=turn<=32.0001,
                    'unsafe adjustment')
            if not weight:
                require(gap+lift>=-.001,'unresolved quiet penetration')
                maximum=max(maximum,lift)
        pending=[]
        poses+=1
    require(not pending and poses>0 and maximum>.2,'no complete challenged quiet pose')
    return poses,maximum


def native_controls():
    moving='WILDS_COASTAL member=7 t=8.0 preview=1 travel=1.00000'
    text='\n'.join([f'WILDS_HOOF member=7 t=7.0 limb={i} gap=-1.25 lift=1.30 turn=6.' for i in range(4)]
                   +['WILDS_COASTAL member=7 t=7.0 preview=1 travel=0.00000',moving])
    require(audit(text,'7')==(1,1.3),'quiet pose')
    for a,b in [('t=7.0','t=8.0'),('limb=0','limb=2'),('preview=1','preview=0'),('turn=6.','turn=55.'),
                ('member=7','member=8'),('lift=1.30','lift=0.1'),('gap=-1.25','gap=nan'),
                ('travel=1.00000','travel=0.5'),('member=7','rejected=7')]:
        try:audit(text.replace(a,b,1),'7')
        except ValueError:continue
        raise ValueError('bad native trace accepted')
    print('PASS singular, turn, reach and nine negative pose controls')


if __name__=='__main__':
    if sys.argv[1:2]==['--log']:
        live=Path(sys.argv[2]).read_text(errors='replace')
        prior=runpy.run_path(str(HERE/'CoastalWalk.py'))
        prior['verify'](live,277067188,True,True)
        print('PASS preview, complete frames and peak quiet lift cm',audit(live,'2830876376'))
    else:
        test(*map(Path,sys.argv[1:]))

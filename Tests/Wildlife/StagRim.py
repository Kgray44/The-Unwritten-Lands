"""Replay actual Coastal146 weighted hoof vertices against the recorded glade."""
import hashlib
import json
import math
from pathlib import Path
import re
import struct
import sys
import StagGround as rest

require=rest.require
RANGES=(0,6,12,19,25)
ANGLE=(.35,-.61,1.39,-2.43,2.87)


def vertices(source):
    data=source.read_bytes()
    require(hashlib.sha256(data).hexdigest()==rest.base['DIGEST'],'source identity')
    n=int.from_bytes(data[12:16],'little')
    doc=json.loads(data[20:20+n])
    joints=doc['skins'][0]['joints']
    view=memoryview(data)[28+n:]
    lower=[{} for _ in range(4)]
    for i,row in enumerate(struct.iter_unpack('<3f20x4B4f',view[:10856248])):
        if row[1]>.05:continue
        p=rest.base['cm'](row[:3])
        k=min(range(4),key=lambda j:math.dist(p,rest.SOLES[j]))
        toe=(0,6,30,35)[k]
        weights={joints[j]:w for j,w in zip(row[3:7],row[7:]) if w>0}
        require({toe,toe+1}<=weights.keys()<={toe,toe+1,toe+2} and
                abs(sum(weights.values())-1.)<.0002,'unexpected influence')
        lower[k][i]=(p,weights.get(toe+2,0.)/sum(weights.values()))
    require([len(rows) for rows in lower]==[806,771,808,759],'rest footprint')
    return lower


def select(row,count=6):
    planes=[]
    for ring in (0.,.045,.09,.135,.18):
        for j in range(32 if ring else 1):
            x,y=ring*math.cos(j*math.pi/16),ring*math.sin(j*math.pi/16)
            heights={i:p[2]+x*p[0]+y*p[1] for i,(p,w) in row.items()}
            planes.append((heights,min(heights.values())))
    picks=[]
    for _ in range(count):
        if not picks: facing=planes[0][0]
        else:
            _,index=max((min(h[j] for j in picks)-low,i) for i,(h,low) in enumerate(planes))
            facing=planes[index][0]
        picks.append(min(facing,key=facing.get))
    return tuple(picks)


def rim(lower):
    header=rest.HERE.parents[1]/'Source/UnwrittenLands/Wildlife/WildHoofBed.h'
    text=header.read_text().split('static const Contact Samples[]={')[1].split('};')[0]
    records=[tuple(map(float,m)) for m in re.findall(
        r'\{\{([-\d.]+),([-\d.]+),([-\d.]+)\},([-\d.]+)\}',text)]
    require(len(records)==RANGES[-1] and len(lower)==4,'header size')
    require('Begin[]={'+','.join(map(str,RANGES))+'};' in header.read_text(), 'leg ranges')
    require('.165-Edit.Gap' in header.read_text(), 'contact target')
    return records


def world(pos,heading,h):
    x,y=pos
    co,si=math.cos(heading),math.sin(heading)
    def bed(f,r):return h(x+co*f-si*r,y+si*f+co*r)
    center=bed(0.,0.)
    pitch=math.atan2(bed(38.,0.)-bed(-38.,0.),76.)
    roll=-math.atan2(bed(0.,21.)-bed(0.,-21.),42.)
    require(abs(pitch)<math.radians(16.) and abs(math.tan(roll)*42.)<=12.,'pose guard')
    sr,cr=math.sin(roll),math.cos(roll)
    sp,cp=math.sin(pitch),math.cos(pitch)
    def gap(point):
        xx,yy,zz=point
        px,py,pz=rest.PIVOT
        dx,dy,dz=(xx-px)*rest.SCALE,(yy-py)*rest.SCALE,(zz-pz)*rest.SCALE
        f,r,z=cp*dy+sp*(-sr*dx-cr*dz),-cr*dx+sr*dz,sp*dy+cp*(sr*dx+cr*dz)
        return center+z-bed(f,r)
    return gap,(cp*sr,sp,cp*cr)


def deformed(rows,leg,up,lift):
    if abs(lift)<=.0001:return 0.,(p for p,w in rows.values())
    displacement=rest.mul(up,lift/rest.SCALE)
    result=rest.solve(leg,displacement)
    require(result is not None,'invalid bend')
    end,turn=result
    # Recover the changed lower link. The counter-rotated foot and toe
    # share a translation. A heel vertex can also follow the rotated hock.
    a,b,c,d,sole=leg
    goal=rest.add(d,displacement)
    ab,bd=math.dist(a,b),math.dist(b,d)
    length=math.dist(a,goal)
    axis=rest.unit(rest.sub(goal,a))
    pole=rest.sub(rest.sub(b,a),rest.mul(axis,rest.dot(rest.sub(b,a),axis)))
    along=(ab*ab+length*length-bd*bd)/(2.*length)
    raised=rest.add(a,rest.add(rest.mul(axis,along),rest.mul(rest.unit(pole),math.sqrt(ab*ab-along*along))))
    rotation=rest.arc(rest.sub(d,b),rest.sub(goal,raised))
    require(math.dist(end,rest.add(sole,displacement))<1.e-7,'anchor slide')
    def move(p,w):
        if not w:return (p[0]+displacement[0],p[1]+displacement[1],p[2]+displacement[2])
        v=rest.sub(p,d)
        return rest.add(goal,rest.add(rest.mul(v,1.-w),rest.mul(rest.base['rotate'](rotation,v),w)))
    return turn,(move(p,w) for p,w in rows.values())


def fit(low,travel):
    delta=min(7.5,max(-1.,.165-low))
    return delta*(1.-travel)*(max(0.,1.-travel*10.) if delta<0. else 1.)


def compare(source,bed,log):
    legs=rest.quiet(source)
    lower=vertices(source)
    samples=rim(lower)
    h=rest.terrain(bed)
    sites=rest.route(log,h)
    # Final holdout is a rotated 11-sector sequence, independent of
    # the stops, development headings and previous failed challenge.
    for name,turns in [('stops',(0.,)),('development',ANGLE),
                       ('challenge',tuple((i+.5)*math.pi*(3.-math.sqrt(5.)) for i in range(8))),
                       ('blind',tuple((i+.271)*2*math.pi/11 for i in range(11)))]:
        baseline=[]
        proposed=[]
        rotations=[]
        used=[]
        for pos,angle in sites:
            for yaw in turns:
                gap,up=world(pos,angle+yaw,h)
                for k,(leg,rows) in enumerate(zip(legs,lower)):
                    sole=min(6.,max(0.,.05-gap(leg[-1])))
                    low=min(gap(p[:3]) for p in samples[RANGES[k]:RANGES[k+1]])
                    adjust=fit(low,0.)
                    _,first=deformed(rows,leg,up,sole)
                    turn,second=deformed(rows,leg,up,adjust)
                    baseline.append(min(map(gap,first)))
                    proposed.append(min(map(gap,second)))
                    rotations.append(turn)
                    used.append(adjust)
        print(name,len(proposed),'one-point',sum(g<0 for g in baseline),min(baseline),max(baseline),
              'patch',sum(g<0 for g in proposed),min(proposed),max(proposed),
              'largest turn',max(rotations),'shift',min(used),max(used))
        require(min(baseline)<-.1 and min(proposed)>0. and max(proposed)<.25 and
                max(rotations)<32. and min(used)>-1. and max(used)<7.5,'contact loss')
    require(fit(.8,0.)<0. and fit(.8,.1)==0. and fit(-8.,.5)==3.75 and fit(-8.,1.)==0.,
            'travel weight')
    controls()


def audit(text,member,preview=True):
    pending=[]
    quiet=0
    peak=0.
    for line in text.splitlines():
        if 'WILDS_HOOF ' not in line and 'WILDS_COASTAL ' not in line:continue
        d=dict(re.findall(r'(\w+)=([^\s]+)',line))
        require('rejected' not in d,'rejected pose')
        if d['member']!=member:continue
        if 'WILDS_HOOF ' in line:
            i=len(pending)
            require(i<4 and d['limb']==str(i) and RANGES[i]<=int(d['patch'])<RANGES[i+1],'wrong patch')
            pending.append(d)
            continue
        require(d['preview']==str(int(preview)),'preview')
        travel=float(d['travel'])
        require(0.<=travel<=1.,'travel')
        if travel==1. and not pending:continue
        require(len(pending)==4,'missing contact')
        for foot in pending:
            gap,lift,turn=(float(foot[k]) for k in ('gap','lift','turn'))
            require(foot['t']==d['t'] and math.isfinite(gap) and
                    abs(lift-fit(gap,travel))<.00008 and 0.<=turn<=32.0001,'wrong correction')
            if not travel:
                require(.164<=gap+lift<=.166,'saturated')
                peak=max(peak,lift)
        quiet+=int(not travel)
        pending=[]
    require(not pending and quiet and peak>.2,'no quiet challenge')
    return quiet,peak


def controls():
    text='\n'.join([f'WILDS_HOOF member=7 t=1 limb={i} gap=-2. lift=2.165 turn=7. patch={j}'
                    for i,j in enumerate(RANGES[:-1])]+['WILDS_COASTAL member=7 t=1 preview=1 travel=0.'])
    require(audit(text,'7')==(1,2.165),'bad control')
    for a,b in [('patch=0','patch=-1'),('patch=12','patch=11'),('t=1','t=0'),('lift=2.165','lift=2.05'),
                ('preview=1','preview=0'),('turn=7.','turn=36.'),('gap=-2.','gap=nan'),
                ('member=7','rejected=7'),('gap=-2. lift=2.165','gap=-9. lift=7.5')]:
        try:audit(text.replace(a,b,1),'7')
        except ValueError:continue
        raise ValueError('unsafe footprint control')
    print('PASS travel fade and nine bad receipts refused')


if __name__=='__main__':
    if sys.argv[1:2]==['--log']:
        require(sys.argv[3:] in ([],['--play']),'expected --log LOG [--play]')
        preview='--play' not in sys.argv
        text=Path(sys.argv[2]).read_text(errors='replace')
        rest.runpy.run_path(str(rest.HERE/'CoastalWalk.py'))['verify'](text,277067188,preview,True)
        print('PASS complete quiet poses and peak shift cm',audit(text,'2830876376',preview))
    else:
        compare(*map(Path,sys.argv[1:]))

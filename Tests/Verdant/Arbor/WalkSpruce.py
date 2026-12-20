"""Count the living axes behind the registered 6b16133d SurveyWalk meshes.
The counts come from two independent mesh totals, not the number of seeds.
Does not infer old tree poses, missing site inputs, or pixels hidden by depth.
"""
import argparse
from collections import Counter
from math import cos, sin, tan, tau, hypot, floor, radians, degrees
from pathlib import Path
import re
from statistics import mean

MASK=(1<<64)-1
PINS=('9fd5b4e0eb90aebe','38ba531f3b93862a','26af11fa0fe41b8b',
      '2bfa824293309d0b','7be1abe75f1a6b5c','e984271bb80a38c9')


def draw(key,n,ch=0):
    h=(key+0x9e3779b97f4a7c15*(1+n+65536*ch))&MASK
    h=((h^(h>>30))*0xbf58476d1ce4e5b9)&MASK
    h=((h^(h>>27))*0x94d049bb133111eb)&MASK
    return ((h^(h>>31))>>40)/16777216.


def address(r):
    # Chart salt and exact scale/yaw are not present in the capture.
    # Use only the signed cell and the registered island pivot.
    ident=int(r['id'])
    j,i=divmod(ident&0xffffff,640)
    if (floor(float(r['x'])/3.2),floor(float(r['y'])/3.2))!=(i-320,j-320):
        raise ValueError('wrong signed cell '+r['id'])


def decode(r):
    # AxisWood, Buttress, four top sprays and Bough in TreeGeometry.h.
    level=int(r['lod'])
    v,t=int(r['v']),int(r['tris'])
    n,h,b,flush=(None,(10,6,6,6),(7,4,4,4),(4,3,0,4))[level]
    key=int(r['model'],16)
    kinds=[('single',19),('fork',19),('snap',13+int(4*draw(key,6)))]
    choices=[]
    for style,rings in kinds:
        fork=int(style!='single')
        snap=int(style=='snap')
        remaining_v=v-(rings*(n+1)+snap+fork*6*(h+1)+35*(b+1 if b else 0)+4*flush)
        remaining_t=t-((rings-1)*2*n+snap*n+fork*10*h+56*b+4*(flush-2))
        # L1 dead axis has three four-vertex rings and an end cap.
        # L2 and L3 omit dead arms entirely. Never count that as zero deaths.
        dv,dt=(None,(62,52),(28,14),(8,4))[level]
        for dead in range(91 if level==1 else 1):
            live,residual=divmod(remaining_v-dead*13,dv)
            if residual or remaining_t!=live*dt+15*dead or live<4 or live+dead>90:
                continue
            # A snapped top has a nine-season main axis. The others use
            # 12–14 seasons. A relay adds five. Interior vetoes only remove buds.
            budget=0
            for parent in range(fork+1):
                count=5 if parent else 9 if snap else 12+int(3*draw(key,44))
                budget+=sum(4-parent+int(2*draw(key,256+512*parent+16*y,2)) for y in range(count))
            if live+dead>budget or (level==1 and style!='fork' and live+dead!=budget):
                continue
            choices.append((style,live,dead if level==1 else None))
    if len(choices)!=1:
        raise ValueError((r,choices))
    return choices[0]


def bearings(r):
    # The first main whorl is below every fork and exempt from mortality.
    # These are the source shoot departure bearings before turn, yaw and
    # final opening response. The tangent is NOT the final branch heading.
    key=int(r['model'],16)
    k=256
    start=draw(key,31)*tau+.42*(2*draw(key,k)-1)
    buds=4+int(2*draw(key,k,2))
    return [start+tau*(j+.2*(2*draw(key,k+j+1,3)-1))/buds for j in range(buds)]


def whorl(r):
    a=bearings(r)
    buds=len(a)
    gaps=[round(degrees((a[(j+1)%buds]-v)%tau),1) for j,v in enumerate(a)]
    return min(tuple(gaps[j:]+gaps[:j]) for j in range(buds))


def ease(v):
    t=min(1.,max(0.,v))
    return t*t*(3.-2.*t)


def shaft(rows):
    # Actual centre displacement at retained rings, in unscaled cm.
    # Height 156 is a ring, not a ray into a packed low-sided trunk.
    for z in (128,156,304,430):
        drift=[(1.15+1.95*draw(int(r['model'],16),7))*ease((z-128.)/302.) for r in rows]
        print('axis',z,'cm min/mean/max',*[round(f(drift),4) for f in (min,mean,max)])


def response(rows):
    # Isolate the A84 terminal equation. Common horizontal 160 cm arm at
    # 268 cm, origin on axis. Use logged age and pre-turn bearings. Four
    # open bank normals in local space, not reconstructed river placements.
    drawn=[]
    falls=[]
    kept=0
    counts=Counter()
    for r in rows:
        key=int(r['model'],16)
        for bank in (0.,tau/4,tau/2,3*tau/4):
            active=0
            for bud,a in enumerate(bearings(r),257):
                u=a-bank
                access=ease(cos(u)/.86)*(.72+.28*draw(key,bud,71))
                if access<.02:
                    kept+=1
                    continue
                assert cos(u)>0.
                active+=1
                x,y=.54*cos(u)+.46,.54*sin(u)
                scale=(31.+.22*160.)*access/hypot(x,y)
                xx,yy=160.*cos(u)+x*scale,160.*sin(u)+y*scale
                radius=hypot(xx,yy)
                roll=(200.+39.*(radius-200.)/(radius-161.))/radius if radius>200. else 1.
                fall=access*(56.+26.*float(r['age'])+15.*draw(key,bud,73))*.96
                room=268.-202.-9.*draw(key,bud,74)
                down=room*fall/hypot(room,fall)
                assert radius*roll+49.5<=291. and 268.-down-8.>=147.
                drawn.append(xx*roll-160.*cos(u))
                falls.append(down)
            counts[active]+=1
    print('controlled first whorl, cm only. Moved / held / moved per whorl',
          len(drawn),kept,sorted(counts.items()),'mean bankward / down',round(mean(drawn),2),round(mean(falls),2))


def visits(path):
    rows=[]
    groups=[]
    eyes={}
    shots={}
    seed=0
    for line in path.read_text(encoding='utf8',errors='replace').splitlines():
        if 'PROVINCE_TREE ' in line:
            rows.append(dict(p.split('=',1) for p in line.split('PROVINCE_TREE ')[1].split()))
        elif 'PROVINCE_GROVE ' in line:
            g=dict(p.split('=',1) for p in line.split('PROVINCE_GROVE ')[1].split())
            if g['recipe']!='6901' or sum(int(r['v']) for r in rows)!=int(g['vertices']):
                raise ValueError('different recipe or vertices')
            samples=[r for r in rows if r['form']=='101']
            if len(samples)!=int(g['spruce']):raise ValueError('incomplete log')
            groups.append((g['stamp'],samples))
            rows=[]
        elif 'PROVINCE_GRID seed=' in line:
            seed=int(line.split('seed=')[1].split()[0])
        elif 'PROVINCE_EYE frame=' in line:
            e=dict(p.split('=',1) for p in line.split('PROVINCE_EYE ')[1].split())
            idx=int(re.search(r'\[\s*(\d+)\]LogTemp:',line)[1])
            eyes.setdefault(seed,[]).append((idx,e))
        elif 'Tracing Screenshot "ScreenShot' in line:
            m=re.search(r'\[\s*(\d+)\].*ScreenShot(\d+)" taken with size: 1280 x 720',line)
            if m:shots[int(m[2])]=int(m[1])
    if rows or tuple(g[0] for g in groups)!=PINS:raise ValueError('not Valley159Q')
    return groups,eyes,shots


def project(r,eye):
    x,y,z=[float(r[k]) for k in ('x','y','z')]
    dx=x-eye[0]
    dy=y-eye[1]
    dz=z-eye[2]
    a,p=eye[3:]
    forward=dx*cos(a)+dy*sin(a)
    right=dy*cos(a)-dx*sin(a)
    depth=forward*cos(p)+dz*sin(p)
    if depth<=0.:return None
    f=640./tan(radians(41.5))
    return 640.+f*right/depth,360.-f*(dz*cos(p)-forward*sin(p))/depth,hypot(dx,dy)


def subjects(samples,eyes,shot):
    # Use the whole bracketing camera interval, without claiming a frame tap.
    frames=[((i-shot+500)%1000-500,e) for i,e in eyes]
    _,lo=max((d,e) for d,e in frames if d<=0)
    _,hi=min((d,e) for d,e in frames if d>0)
    def camera(e):
        return [*(.01*float(v) for v in e['eye'].split(',')),radians(float(e['yaw'])),radians(float(e['pitch']))]
    for r in samples:
        pair=[project(r,camera(e)) for e in (lo,hi)]
        if any(p is None or not (0<p[0]<1280 and 0<p[1]<720 and p[2]<18.) for p in pair):
            continue
        style,live,dead=decode(r)
        print(' ',r['id'],r['model'],r['lod'],style,live,dead,'pivot pixels',
              [(round(p[0]),round(p[1])) for p in pair],whorl(r))


def check(r):
    address(r)
    style,_,_=decode(r)
    key=int(r['model'],16)
    # Exposure is unlogged. Bound it over the complete allowed range.
    age=float(r['age'])
    lo=.18+.18*(age-.0001)
    hi=.18+.31+.18*(age+.0001)
    if (not 0.<=age<=1. or (style=='single' and draw(key,4)<lo) or
        (style!='single' and draw(key,4)>=hi) or
        (style=='snap' and draw(key,5)>=.74) or (style=='fork' and draw(key,5)<.22)):
        raise ValueError('split incompatible with logged age')
    for field in ('v','tris'):
        invalid={**r,field:str(int(r[field])+1)}
        try:
            decode(invalid)
        except ValueError:
            continue
        raise ValueError('accepted single-count damage '+r['id'])


def audit(path):
    groups,eyes,shots=visits(path)
    allrows=[]
    for j,(stamp,rows) in enumerate(groups):
        seed=(232,204,17437)[j//2]
        if not all((int(r['id'])>>32)==seed for r in rows):raise ValueError('seed')
        counts=[decode(r) for r in rows]
        print(seed,'upper' if j%2 else 'start',stamp,'L1..3',
              [sum(r['lod']==str(l) for r in rows) for l in (1,2,3)],
              'single/fork/snap',[sum(s==kind for s,_,_ in counts) for kind in ('single','fork','snap')],
              'live min/mean/max',min(l for _,l,_ in counts),round(mean(l for _,l,_ in counts),2),max(l for _,l,_ in counts))
        if j in (0,2):
            n=6 if not j else 25
            subjects(rows,eyes[seed],shots[n])
        allrows.extend(rows)
    for r in allrows:check(r)
    if len(set(r['id'] for r in allrows))!=len(allrows):raise ValueError('repeat stem')
    shaft(allrows)
    print('age and split constraints passed, +1 count corruptions rejected',2*len(allrows))
    response(allrows)
    print('spruces',len(allrows),'distinct first-whorl angle gaps at .1 degree',len(set(map(whorl,allrows))))
    for level in ('1','2','3'):
        group=[r for r in allrows if r['lod']==level]
        counts=[decode(r) for r in group]
        print('L'+level,len(group),'live',sum(k[1] for k in counts),
              'dead wood',sum(k[2] for k in counts) if level=='1' else 'omitted',
              'distinct vertex/triangle totals',len(set((r['v'],r['tris']) for r in group)),
              'most common',Counter((r['v'],r['tris']) for r in group).most_common(1))


if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('log',type=Path)
    audit(ap.parse_args().log)

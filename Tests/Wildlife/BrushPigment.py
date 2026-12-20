"""BrushWalk-147 LOD0 coat import control, no Unreal invocation or writes.

Use the actual exported GLB. Add the two -WarrenCoatAudit logs AFTER
the ordinary private BrushFit checks have passed on the same files.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import re
import struct

SHA='8341b08fa9e0a8f6f3a773ea7f129371a46673aadb8ca0516587c3d912a913ac'
PALETTE=((5,3,3),(6,4,3),(27,21,18),(35,23,17),
         (49,25,16),(80,43,26),(103,44,34),(163,131,95))
GRID=(.007962,.005854,.009917)
STAMP=6353926943150300019
TAG='WILDS_COAT '
RECORD=re.compile(TAG+r'generation=(\d+) vertices=(\d+) unique=1660 wet=120 rounded=(\d+) stamp='
                  +str(STAMP)+r'(?=\r?$)',re.M)


def check(ok,why):
    if not ok:
        raise ValueError(why)


def source(file):
    check(file.stat().st_size==1965340,'size')
    raw=file.read_bytes()
    check(hashlib.sha256(raw).hexdigest()==SHA,'source mismatch')
    size=int.from_bytes(raw[12:16],'little')
    gltf=json.loads(raw[20:20+size])
    def channel(name,fmt):
        index=gltf['meshes'][0]['primitives'][0]['attributes'][name]
        a=gltf['accessors'][index]
        v=gltf['bufferViews'][a['bufferView']]
        i=28+size+v['byteOffset']+a.get('byteOffset',0)
        check(a['count']==1660 and v['byteLength']==1660*struct.calcsize(fmt),'layout')
        return struct.iter_unpack(fmt,raw[i:i+v['byteLength']])
    # UE GLTF ConvertVec3, metres to centimetres. Linear UNORM8.
    rows=[((100*x,100*z,100*y),tuple(round(t*255) for t in c))
          for (x,y,z),c in zip(channel('POSITION','<3f'),channel('COLOR_0','<4f'),strict=True)]
    check(tuple(sorted({c[:3] for _,c in rows}))==PALETTE,'pigment set')
    # Grid phase is near the middle of each largest empty interval modulo
    # 0.01 cm. The pin must distinguish every reference vertex even after
    # float32 and have >0.00005 cm to the nearest bin edge on each axis.
    margin=min(abs(k-round(k))*.01 for p,_ in rows
               for k in [(v-o)*100 for v,o in zip(p,GRID)])
    check(margin>.00005,'reference near cell edge')
    return rows


def audit(rows):
    check(1660<=len(rows)<=3228*3,'outside topology')
    cells={}
    rounded=0
    for point,c in rows:
        check(c[3]==255 and all(abs(v)<=40 for v in point),'alpha or position')
        match=[q for q in PALETTE if max(abs(x-y) for x,y in zip(q,c))<=int(q[0]>=9)]
        check(len(match)==1,'foreign or ambiguous pigment')
        rgb=match[0]
        rounded+=rgb!=c[:3]
        xyz=tuple(math.floor((v-o)*100)+4096 for v,o in zip(point,GRID))
        check(cells.setdefault(xyz,rgb)==rgb,'conflicting seam')
    check(len(cells)==1660 and sum(c[0]<9 for c in cells.values())==120,'lost wet face or body')
    h=14695981039346656037
    for (x,y,z),(r,g,b) in sorted(cells.items()):
        packed=(x<<50)|(y<<37)|(z<<24)|(r<<16)|(g<<8)|b
        h=((h^packed)*1099511628211)&((1<<64)-1)
    check(h==STAMP,'reference position or pigment mismatch')
    return rounded


def visit(text):
    check(text.count(TAG)==1 and text.count('WILDS_BRUSH begin=')==1 and
          text.count('WILDS_BRUSH end=')==1 and 'WILDS_BRUSH fallback=' not in text,'pair count')
    result=RECORD.search(text)
    check(result,'invalid native pigment result')
    generation,count,rounded=map(int,result.groups())
    check(0<generation and 1660<=count<=9684 and 0<=rounded<=count-120,'invalid counters')
    walk=re.search(r'WILDS_WALK start=2712963596 mode=(?:Interrupt|Withdraw) generation=(\d+) ',text)
    check(walk and int(walk[1])==generation,'wrong live walk')
    begin=f'WILDS_BRUSH begin={generation} key=2712963596 id=2218310907 '
    end=f'WILDS_BRUSH end={generation} sampled=1 rejected=0'
    pose=re.search(r'WILDS_BRUSH role=EnterFold [^\r\n]*? generation=(\d+) vertices=(\d+) ',text)
    check(pose and pose.groups()==(str(generation),str(count)) and
          walk.end()<=text.find(begin)<result.start()<pose.start()==text.find('WILDS_BRUSH role=')<text.find(end),
          'unpaired coat and fold')


def negatives(rows):
    def reject(fn,value):
        try:
            fn(value)
        except ValueError:
            return 1
        raise AssertionError('bad evidence accepted')
    wet=next(i for i,(p,c) in enumerate(rows) if p[0]>17 and c[0]<9)
    eye=next(i for i,(p,c) in enumerate(rows) if c[0]==6)
    fur=next(i for i,(p,c) in enumerate(rows) if c[0]==103)
    def replace(i,pair):
        return rows[:i]+[pair]+rows[i+1:]
    p,c=rows[wet]
    q,d=rows[eye]
    v,w=rows[fur]
    check(audit(rows)==0,'linear')
    check(audit(rows[::-1]+rows[::3])==0,'order or seam')
    check(audit(replace(fur,(v,(102,*w[1:]))))==1,'matte tolerance')
    f32=lambda x:struct.unpack('<f',struct.pack('<f',x))[0]
    for drift in (-.00004,.00004):
        check(audit([(tuple(f32(x+drift) for x in pt),col) for pt,col in rows])==0,'drift')
    def gamma(x):
        u=x/255.
        return round(255*(12.92*u if u<=.0031308 else 1.055*u**(1/2.4)-.055))
    swap=replace(eye,(q,c))
    swap[wet]=(p,d)
    count=sum(reject(audit,bad) for bad in (
        [(pt,(255,)*4) for pt,_ in rows],
        [(pt,tuple(map(gamma,col))) for pt,col in rows],
        rows+[(p,d)],replace(wet,(p,(*c[:3],254))),replace(wet,(p,w)),
        replace(wet,(q,d)),replace(fur,(v,(101,*w[1:]))),swap,
        replace(wet,((p[0]+.012,*p[1:]),c)),replace(wet,((math.nan,*p[1:]),c)),
        [((x,z,y),col) for (x,y,z),col in rows]))
    tag=f'{TAG}generation=12 vertices=1660 unique=1660 wet=120 rounded=0 stamp={STAMP}\n'
    first=('WILDS_WALK start=2712963596 mode=Interrupt generation=12 clock=9\n'
           'WILDS_BRUSH begin=12 key=2712963596 id=2218310907 world=control\n')
    pose='WILDS_BRUSH role=EnterFold u=0 generation=12 vertices=1660 ground=.1\n'
    last='WILDS_BRUSH end=12 sampled=1 rejected=0\n'
    log=first+tag+pose+last
    visit(log)
    count+=sum(reject(visit,bad) for bad in (
        log.replace(tag,''),log+tag,log.replace('rounded=0','rounded=1541'),
        log.replace('generation=12 clock','generation=15 clock'),
        log.replace(tag,tag.replace('=12 ','=13 ')),log.replace(tag,tag.replace('1660','1661',1)),
        first+pose+tag+last,log.replace(str(STAMP),'1'),log.replace(last,'WILDS_BRUSH fallback=coat\n')))
    print('PASS isolated GLB and log controls, 1660 unique, 120 wet, 1540 matte, rejected',count)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('glb',type=Path)
    parser.add_argument('--logs',type=Path,nargs=2,metavar=('FIRST','RESTART'))
    args=parser.parse_args()
    raw=source(args.glb)
    if args.logs:
        audit(raw)
        for file,total in zip(args.logs,(2,1)):
            check(file.stat().st_size<=64*1024*1024,'log size')
            prefix,*areas=file.read_text(errors='replace').split('VALLEY_GENESIS recipe=8')
            check(len(areas)==total and TAG not in prefix,'visits')
            for area in areas:
                visit(area)
        print('PASS three native colour records. Also require BrushFit and visual review.')
    else:
        negatives(raw)

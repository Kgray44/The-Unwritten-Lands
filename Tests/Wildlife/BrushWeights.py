"""Read-only LOD0 skin assignment check for the single BrushWalk-147 export."""
from pathlib import Path
import argparse
import json
import math
import re
import struct

import BrushPigment as coat

check=coat.check
STAMP=538759992426102593
MASK=(1<<64)-1
NAMES=('root','pelvis','tail','spine','chest','neck','head','nose','jaw',
       'ear_left','base_front_left','bend_front_left','heel_front_left','front_left',
       'base_rear_left','bend_rear_left','heel_rear_left','rear_left',
       'ear_right','base_front_right','bend_front_right','heel_front_right','front_right',
       'base_rear_right','bend_rear_right','heel_rear_right','rear_right')


def extract(path):
    rows=coat.source(path)
    coat.audit(rows)
    raw=path.read_bytes()
    size=int.from_bytes(raw[12:16],'little')
    doc=json.loads(raw[20:20+size])
    skin,=doc['skins']
    check(tuple(doc['nodes'][n]['name'] for n in skin['joints'])==NAMES,'skeleton order')
    def channel(label,fmt):
        a=doc['accessors'][doc['meshes'][0]['primitives'][0]['attributes'][label]]
        v=doc['bufferViews'][a['bufferView']]
        offset=28+size+v['byteOffset']+a.get('byteOffset',0)
        check(a['count']==1660 and v['byteLength']==1660*struct.calcsize(fmt),'weight layout')
        return struct.iter_unpack(fmt,raw[offset:offset+v['byteLength']])
    return [(xyz,[(NAMES[k],v) for k,v in zip(joints,w) if v])
            for (xyz,c),joints,w in zip(rows,channel('JOINTS_0','<4B'),
                                         channel('WEIGHTS_0','<4f'),strict=True)]


def packed(rows,bits):
    total=(1<<bits)-1
    out=[]
    for xyz,values in rows:
        order=sorted(values,key=lambda x:-x[1])
        check(len(order) in (1,2) and abs(sum(v for k,v in order)-1.)<1.e-6,'influence count')
        q=round(order[0][1]*total)
        out.append((xyz,[(k,(q if j==0 else total-q)*(65535//total)) for j,(k,_) in enumerate(order)]))
    return out


def stamp(rows,bits):
    check(bits in (8,16) and 1660<=len(rows)<=9684,'layout')
    cells={}
    worst=0
    for xyz,weights in rows:
        check(len(weights) in (1,2) and all(k in NAMES and 0<w<=65535 and
              (bits==16 or w%257==0) for k,w in weights),'bad weights')
        check(sum(w for k,w in weights)==65535,'normalization')
        a,*b=sorted((NAMES.index(k),w) for k,w in weights)
        first,q=a
        second=b[0][0] if b else 31
        check(first<second,'duplicate bone')
        hundred=(q*100+32767)//65535
        check((not b and hundred==100) or (b and 0<hundred<100),'disappearing binding')
        error=abs(100*q-65535*hundred)
        check(error<=(25700 if bits==8 else 200),'excess weight error')
        worst=max(worst,error)
        check(all(abs(v)<=40 for v in xyz),'outside position')
        x,y,z=[4096+math.floor((v-o)*100.) for v,o in zip(xyz,coat.GRID)]
        site=(x<<26)|(y<<13)|z
        record=(first<<12)|(second<<7)|hundred
        check(cells.setdefault(site,(record,q))==(record,q),'inconsistent seam')
    check(len(cells)==1660,'lost positions')
    h=14695981039346656037
    split=0
    for site,(record,q) in sorted(cells.items()):
        split+=q!=65535
        h=((h^((site<<17)|record))*1099511628211)&MASK
    check(split==160,'changed mixed weights')
    return h,worst


def audit(rows,bits):
    result,worst=stamp(rows,bits)
    check(result==STAMP,'joint assignment or weight changed')
    return worst


def controls(path):
    rows=extract(path)
    count=0
    for bits in (8,16):
        data=packed(rows,bits)
        worst=audit(data,bits)
        check(worst==audit(data[::-1]+data[:817],bits),'duplicate seams')
        # Mimic a native section containing extra bones and reordered indices.
        skeleton=('scene',*reversed(NAMES),'fork')
        bone_map=[skeleton.index(k) for k in NAMES[::2]+NAMES[1::2]]
        remap={skeleton[j]:i for i,j in enumerate(bone_map)}
        resolved=[(p,[(skeleton[bone_map[remap[k]]],w) for k,w in ws[::-1]]) for p,ws in data]
        check(audit(resolved,bits)==worst,'changed map order')
        def joint(name):
            return next(i for i,(_,v) in enumerate(data) if v==[(name,65535)])
        left=joint('front_left')
        right=joint('front_right')
        ear=joint('ear_left')
        nose=joint('nose')
        blend=next(i for i,(_,v) in enumerate(data) if len(v)==2)
        (a,u),(b,v)=data[blend][1]
        def altered(*changes):
            copy=data.copy()
            for index,value in changes:
                copy[index]=(data[index][0],value)
            return copy
        step=257 if bits==8 else 1
        for bad in (altered((left,data[right][1]),(right,data[left][1])),
                    altered((ear,data[nose][1]),(nose,data[ear][1])),
                    altered((blend,[(a,v),(b,u)])),
                    altered((blend,[(a,u+2*step),(b,v-2*step)])) if bits==8 else
                    altered((blend,[(a,u+4),(b,v-4)])),
                    altered((blend,[(a,u-1),(b,v)])),
                    altered((blend,[(a,u),(a,v)])),
                    altered((blend,[(a,u),(b,v-step),('tail',step)])),
                    altered((left,[('other',65535)])),
                    data+[(data[left][0],data[right][1])],
                    data+[(data[blend][0],[(a,u+step),(b,v-step)])],
                    data[:-1]+[data[0]]):
            try:
                audit(bad,bits)
            except ValueError:
                count+=1
            else:
                raise AssertionError('bad skin accepted')
        print('PASS',bits,'bits, 1660 sites, 160 blended, max fraction error',worst/6553500.)
    print('corruptions rejected',count)


TAG='WILDS_SKIN '
ROW=re.compile(TAG+r'generation=(\d+) vertices=(\d+) unique=1660 blended=160 bits=(8|16) error=(\d+) stamp='+
               str(STAMP)+r'(?=\r?$)',re.M)


def evidence(text,draft=False):
    if not draft:
        coat.visit(text)
    check(text.count(TAG)==text.count(coat.TAG)==1,'missing or duplicated skin')
    match=ROW.search(text)
    color=coat.RECORD.search(text)
    check(match and color and match.groups()[:2]==color.groups()[:2] and
          color.end()<match.start(),'different coat')
    generation,n,bits,error=map(int,match.groups())
    check((generation==0)==draft and 1660<=n<=9684 and error<=(200 if bits==16 else 25700),
          'invalid weight quantization or ticket')
    end='WILDS_DRAFT resources=1' if draft else 'WILDS_BRUSH role='
    if draft:
        check(text.count('WILDS_DRAFT ')==1 and 'WILDS_BRUSH ' not in text,'not a draft')
    else:
        first=text.find('WILDS_RUN leg=')
        check(first<0 or first>match.end(),'late skin check')
    check(text.find(end)>match.end(),'late or failed result')
    return n,bits,error


def protocol():
    def logs(gen):
        coat_row=f'WILDS_COAT generation={gen} vertices=1660 unique=1660 wet=120 rounded=0 stamp={coat.STAMP}\n'
        body=f'{TAG}generation={gen} vertices=1660 unique=1660 blended=160 bits=8 error=10280 stamp={STAMP}\n'
        if not gen:
            return coat_row+body+'WILDS_DRAFT resources=1\n'
        return (f'WILDS_WALK start=2712963596 mode=Interrupt generation={gen} clock=9\n'
                f'WILDS_BRUSH begin={gen} key=2712963596 id=2218310907 world=test\n'+coat_row+body+
                f'WILDS_RUN leg=0 generation={gen}\n'
                f'WILDS_BRUSH role=EnterFold u=0 generation={gen} vertices=1660 ground=.1\n'
                f'WILDS_BRUSH end={gen} sampled=1 rejected=0\n')
    draft,live=logs(0),logs(2)
    check(evidence(draft,True)==evidence(live)==(1660,8,10280),'different import')
    for bad,mode in [(live,True),(draft,False),(draft.replace('resources=1','resources=0'),True),
                     (live.replace('WILDS_SKIN generation=2','WILDS_SKIN generation=4'),False),
                     (draft.replace('vertices=1660','vertices=1661',1),True),
                     (live.replace('blended=160','blended=159'),False),
                     (draft.replace('bits=8','bits=16'),True),
                     (live.replace('error=10280','error=25701'),False),
                     (live.replace(str(STAMP),'0'),False),(live+TAG,False),
                     (live.replace(TAG,'WILDS_RUN leg=0\n'+TAG),False)]:
        try:
            evidence(bad,mode)
        except ValueError:
            continue
        raise AssertionError('invalid log accepted')
    print('rejected 11 malformed evidence cases')


def data(path):
    check(0<path.stat().st_size<=64*1024*1024,'log size')
    text=path.read_text(errors='replace')
    cmd=re.findall(r'(?m)^LogInit: Command Line: ([^\r\n]+)',text)
    check(len(cmd)==1 and '-warrenweightaudit' in cmd[0].lower().split(),'missing audit switch')
    return text


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('glb',type=Path)
    parser.add_argument('--draft',type=Path)
    parser.add_argument('--logs',type=Path,nargs=2,metavar=('FIRST','RESTART'))
    args=parser.parse_args()
    if not args.draft and not args.logs:
        controls(args.glb)
        protocol()
    else:
        audit(packed(extract(args.glb),16),16)
        rows=[]
        if args.draft:
            rows.append(evidence(data(args.draft),True))
        for path,total in zip(args.logs or [],(2,1) if args.logs else (),strict=True):
            prefix,*areas=data(path).split('VALLEY_GENESIS recipe=8')
            check(len(areas)==total and TAG not in prefix,'different walk')
            rows.extend(evidence(area) for area in areas)
        check(len(set(rows))==1,'weight metadata changed between visits')
        print('verified assignment receipts',len(rows),'vertices, bits, max error units',rows[0])

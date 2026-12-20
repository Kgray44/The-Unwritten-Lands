"""Synthetic transaction controls and actual recorded terrain geometry only."""
import csv
import hashlib
import math
from pathlib import Path
import struct
import sys
import InstalledWalk as walk


def corners(offers,terrain):
    check=walk.require
    data=terrain.read_bytes()
    check(hashlib.sha256(data).hexdigest()=='eaaeac7e0dd18def7606ebf02050ec684e6252afc6e0719abda51415b02af752','terrain')
    with offers.open(encoding='utf-8-sig') as f:
        row,=[a for a in csv.DictReader(f) if int(a['Key'])==walk.KEY]
    check((int(row['Id']),int(row['TreeId']))==(walk.EVENT,walk.TREE),'address')
    h=struct.unpack('<66049i',data)
    x,y,z,ox,oy=[float(row[k]) for k in ('X','Y','Z','OutX','OutY')]
    check(math.dist((x,y,z),(-299.3160948483646,238.2390068349247,8.359027546285137))<1.e-10,'lip')
    check(math.dist((ox,oy),(-.5908835846268512,.806756834131898))<1.e-10,'heading')
    check([h[53+187*257+i] for i in (0,1,257)]==[816,808,854],'provider vertices')
    def unit(v):
        return tuple(a/math.hypot(*v) for a in v)
    a,b,c=unit((-ox,-oy,.020*ox-.095*oy))
    i,j,k=unit((.020,-.095,1.))
    side=(j*c-k*b,k*a-i*c,i*b-j*a)
    nearest=1.e9
    for dx in (-75.,0.,87.):
        for dy in (-24.,0.,24.):
            px,py,pz=[100.*base+dx*aim+dy*perp for base,aim,perp in zip((x,y,z),(a,b,c),side)]
            lx,ly=px+30000.,py-23600.
            nearest=min(nearest,lx,ly,(400.-lx-ly)/math.sqrt(2.))
            check(abs(pz-(816.-lx*.02+ly*.095))<1.e-8,'pose vs bed')
    check(nearest>4.84,'different triangle')
    print('PASS nine support stations, nearest edge cm',nearest)


def transaction():
    r,f,k=walk.EVENT,walk.TREE,walk.KEY
    stamp=walk.STAMP
    lines=[f'WOODLAND_FIRST preview=1 offers=15 logs=6 arches=3 tested=9 veto=0 stamp={stamp} granted=0 ms=1.',
           f'WOODLAND_EARLY count=1 ids=ffffffffffffffff parts=477 stamp={stamp} holds=1',
           'WOODLAND_FOOTING ok=1 generation=11 event=0 tier=-1 part=-1 logs=6 arches=3 sheets=24 rails=378 datums=66 pads=144 air=18 stops=66 walls=4',
           f'WILDS_CHAMBER key={k} event={r} generation=11 instance=2 turn_cm=23',
           f'WILDS_COVER begin=11 source=10 digest=845b1ddb receipt={stamp} residents=3',
           f'WOODLAND_BODY installed=1 version=3303 source=10 generation=11 stamp={stamp}',
           f'WILDS_VISIT app={"a"*32} world={"b"*32} key={k} member=1 site={r} parent={f} generation=11',
           f'WILDS_WALK start={k} mode=Interrupt generation=11 clock=7']
    for name in ('approach','roof','return'):
        label=f'view={name} key={k} generation=11 event={r} '
        lines.extend([f'WILDS_SUPPORT {label}tree={f} instance=2 surface=23 face=1234 probes=9 mount_cm=0.001 floor_cm=0.002 collision_cm=0.004 ok=1',
                      f'WILDS_SCREEN {label}wood=3'])
    lines.extend(['WILDS_COVER end=11 residents=3 clock=4','WOODLAND_RETIRE generation=11 requested=1 empty=1'])
    good='\n'.join(lines)
    check=walk.require
    check(walk.installation(good,3303)==(10,11,.04),'good receipt')
    check(walk.installation(good.replace('3303','3302'),3302)==(10,11,.04),'control receipt')
    bad=[good.replace(u,v,1) for u,v in [('installed=1','installed=0'),('3303','3302'),
        ('rails=378','rails=377'),('pads=144','pads=143'),('requested=1','requested=0'),
        ('probes=9','probes=8'),('instance=2','instance=1'),('face=1234','face=33'),
        ('surface=23','surface=56'),('0.004','0.0051'),('ok=1','ok=0'),('source=10','source=9'),
        ('generation=11','generation=8'),('tree='+str(f),'tree=1'),('empty=1','empty=0'),
        (str(r),'9537249463940356182')]]
    bad.extend([good+'\n'+lines[8],'\n'.join(lines[:4]+[lines[5],lines[4]]+lines[6:])])
    for item in bad:
        try:
            walk.installation(item,3303)
        except ValueError:
            continue
        raise AssertionError('accepted bad installation')
    print('PASS two synthetic revisions and',len(bad),'rejections')


if __name__=='__main__':
    corners(*map(Path,sys.argv[1:]))
    transaction()

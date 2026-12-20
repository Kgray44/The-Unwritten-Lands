"""Private V10 inspection. Use -WarrenSight with the original Interrupt
-WarrenCover trial, outside timing. Read the completed log from both visits.
No material, camera-frustum, on-screen pixel or all-angle concealment claim.
"""
import argparse
from pathlib import Path
import re
import ShelterWalk as walk

ALL=(1<<18)-1
CENTER=(1<<8)|(1<<9)
require=walk.require


def observe(text,key,generation,event,instance):
    tags=rf'key={key} generation={generation} event={event} '
    labels=('approach','roof','return')
    groups=re.findall(r'WILDS_OPTICS view=(\w+) '+tags+rf'instance={instance} tier=(\d+) faces=(\d+) '
                      r'physical=(\d+) clear=(\d+) mesh=(\d+) rib_cm=([-\d.]+) mesh_cm=([-\d.]+)',text)
    require([(label,int(tier)) for label,tier,*_ in groups]==
            [(label,tier) for label in labels for tier in range(4)], 'missing or out-of-order views')
    require(text.count('WILDS_OPTICS ')==12,'optics unavailable, additional or foreign record')
    result=[]
    reference={}
    for label,lod,n,a,b,c,contact,surface in groups:
        wood,clear,mesh=map(int,(a,b,c))
        tier=int(lod)
        require(0<int(n)<=20000 and max(wood,clear,mesh)<=ALL and not (wood&clear),'invalid mask or face count')
        screen=walk.only(rf'WILDS_SCREEN view={label} '+tags+
                         r'wood=(\d+) centre=(\d+) clear=(\d+) other=(\d+)',text)
        require(tuple(map(int,screen))==(wood.bit_count(),(wood&CENTER).bit_count(),
                clear.bit_count(),18-wood.bit_count()-clear.bit_count()),'collision masks disagree')
        require(reference.setdefault(label,(wood,clear))==(wood,clear),'collision changed within view')
        require(reference.setdefault(tier,(n,contact,surface))==(n,contact,surface),'changed geometry or rib')
        # A missing tier intersection on the separate rib line is reported
        # independently, never interpreted as a camera ray.
        wall,face=float(contact),float(surface)
        require(0.<wall<=65. and (face==-1. or 0.<face<=65.),'missing physical rib or invalid face')
        if label=='approach':
            require(clear&~mesh,'no jointly open ray')
        else:
            require(wood&mesh&CENTER==CENTER,'collision masks a centre mesh gap')
        result.append((label,tier,(wood&~mesh).bit_count(),(mesh&clear).bit_count(),
                       None if face<0. else round(face-wall,5)))
    return result


def verify(text,place,key):
    walk.verify(text,place,key,'Interrupt',physical=True)
    reports=[]
    for area in text.split('VALLEY_GENESIS recipe=8')[1:]:
        generation=walk.only(rf'WILDS_WALK start={key} mode=\w+ generation=(\d+) ',area)
        event,instance=walk.only(rf'WILDS_CHAMBER key={key} event=(\d+) generation={generation} instance=(\d+)',area)
        trace=area.split(f'WILDS_WALK start={key} ')[1].split('WILDS_WALK event=guarded ')[0]
        reports.append(observe(trace,key,generation,event,instance))
    require(len(reports)==2,'expected two visits')
    return reports


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('place',choices=walk.KEYS)
    p.add_argument('log',type=Path)
    p.add_argument('--key',type=int)
    a=p.parse_args()
    target=walk.KEYS[a.place][0] if a.key is None else a.key
    require(target in walk.KEYS[a.place], 'unsigned site')
    reports=verify(a.log.read_text(errors='replace'),a.place,target)
    print('visit view tier collision_only mesh_only rib_delta_cm')
    for i,rows in enumerate(reports):
        for label,tier,extra,missing,diff in rows:
            print(i+1,label,tier,extra,missing,'OPEN_MESH' if diff is None else diff)
    print('PASS paired centreline geometry only. Review rib differences and actual pictures separately.')

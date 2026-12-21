"""Closed Core A–D crossings, 937adf36. Signed stop, image, submitted eye and HISM checks."""
import argparse
import json
import math
from pathlib import Path
import re

import CanopyCost as c

require=c.require
# Tests/Landscape/CanopyWalk.h. Station ordinals remain forward even on return.
SLICES=((1,0,80,-80,'SWSWWNNN',(0,2,4,6,8)),(1,11,56,-76,'SSSS',(0,1,2,3,4)),
        (0,19,-4,-12,'EEEEEESS',(0,2,4,6,8)),(0,47,32,0,'NNEENNENE',(0,1,3,5,9)))


def finite(text,n):
    values=list(map(float,text.split(',')))
    require(len(values)==n and all(math.isfinite(x) for x in values),'Invalid camera or ground')
    return values


def route(text,living):
    def entries(tag):
        return [c.fields(x) for x in re.findall(r'\b'+tag+r' ([^\r\n]+)',text)]
    marker,=entries('LL_CROSS')
    arm=int(marker['arm'])
    require(1<=arm<=4 and marker['reverse'] in ('0','1'),'Unknown slice')
    survey,first,x,y,moves,stations=SLICES[arm-1]
    back=marker['reverse']=='1'
    name='ABCD'[arm-1]+('Reverse' if back else '')
    require(marker==dict(arm=str(arm),reverse=str(int(back)),digest='845b1ddb',
                         first=str(first),last=str(first+len(moves)),treatment=str(int(living))),
            'Incorrect treatment or survey range')
    actual=[(int(n),k) for k,n in re.findall(c.pace.COMMAND,text)]
    third=not any(k=='Input.+key V' for _,k in actual)
    inputs=[] if third else [(1002,'Input.+key V'),(1003,'Input.-key V')]
    require(actual==c.w.EDGES[:12]+inputs+[(1090,'Genesis.BookRoute V15Canopy'+name)],
            'Wrong camera or route')
    grid=[(x,y)]
    for m in moves:
        x+=4*((m=='E')-(m=='W'))
        y+=4*((m=='N')-(m=='S'))
        grid.append((x,y))
    targets=list(range(len(moves)-1,-1,-1) if back else range(1,len(grid)))
    check,=entries('V15_READY')
    end,=entries('V15_END')
    require(check['probes']==str(16*len(moves)+1) and end['probe']==check['probes'] and
            end['digest']==marker['digest'] and end['survey']==str(survey) and
            end['reverse']==marker['reverse'] and int(end['target'])==targets[-1] and
            end['visits']=='5' and end['result']=='complete' and not re.search(r'\bV15_(BLOCK|SUPPORT)\b',text),
            'Failed preflight or incomplete crossing')
    edges=entries('V15_EDGE')
    require([int(r['to']) for r in edges]==targets,'Wrong approach')
    stops=entries('V15_STOP')
    order=list(range(4,-1,-1) if back else range(5))
    require([int(r['stop']) for r in stops]==order,'Missing station')
    for r,i in zip(stops,order):
        v=stations[i]
        require(r['survey']==str(survey) and r['digest']==marker['digest'] and
                r['reverse']==marker['reverse'] and int(r['vertex'])==v and
                math.dist(grid[v],(float(r['x']),float(r['y'])))<=.301 and math.isfinite(float(r['feet'])),
                'Different stop or support')
    return dict(name=name,living=living,third=third,order=order,preflight=check,edges=edges,stops=stops,end=end)


def witnesses(text,walk):
    """Unwrap the game-thread prefix against MOTION_HOST. Never use delayed render log prefixes."""
    expected=[(i,j) for i in walk['order'] for j in range(1 if walk['third'] else 5)]
    pending=None
    queue=[]
    host={}
    by_tag={tag:{} for tag in ('RAD_VIEW','RAD_BUFFER','RAD_CRYSTAL','MOTION_CLOTH','RAD_CANOPY','RAD_CANOPY_STATE')}
    for line in text.splitlines():
        item=re.search(r'\]\[\s*(\d+)\]\w+: Display: (MOTION_HOST|V15_VIEW|DEEP_VIEW|RAD_VIEW|RAD_BUFFER|RAD_CRYSTAL|MOTION_CLOTH|RAD_CANOPY|RAD_CANOPY_STATE|Tracing Screenshot) (.+)$',line)
        if not item:
            continue
        prefix,tag,raw=item.groups()
        if tag=='Tracing Screenshot':
            shot=re.fullmatch(r'"ScreenShot(\d+)" taken with size: 1600 x 900',raw)
            require(shot and int(shot[1])==len(queue) and pending and int(prefix)==pending['frame']%1000,
                    'Unmatched screenshot')
            queue.append(pending)
            pending=None
            continue
        d=c.fields(raw)
        if tag=='MOTION_HOST':
            f=int(d['f'])
            if f<1091:
                continue
            require(f not in host,'Duplicate movement frame')
            host[f]=(int(prefix),d)
        elif tag in by_tag:
            f=int(d['f'])
            if f<1091:  # Loading can submit more than one view at f0.
                continue
            require(f not in by_tag[tag],'Duplicate '+tag)
            by_tag[tag][f]=d
        else:
            require(not pending and host,'Unanchored camera')
            f=next(reversed(host))
            require(f%1000==int(prefix)==host[f][0] and host[f][1]['first']==str(int(not walk['third'])),
                    'Camera frame or perspective mismatch')
            finite(d['xyz_cm'],3)
            finite(d['direction'],2)
            pending=dict(frame=f,index=len(queue),stop=int(d['stop']),view=int(d.get('view','0')),request=d)
    require(not pending and [(s['stop'],s['view']) for s in queue]==expected,'Missing view or bearing')
    for s in queue:
        f=s['frame']
        v,b,eye,cloth=(by_tag[k].get(f) for k in ('RAD_VIEW','RAD_BUFFER','RAD_CRYSTAL','MOTION_CLOTH'))
        require(v and b and cloth and v['primary']==v['output']=='0,0,1600,900'
                and v['secondary']==v['target']==b['size']=='1600,900' and v['cut']=='0'
                and v['aa']=='4' and float(v['blur'])==0 and float(v['fov'])==float(s['request']['fov']),
                'Unverified primary, lens or weather')
        s['render']={k:v[k] for k in ('primary','secondary','output','aa','jitter','historyPct','evBias','fov')}
        s['weather']={k:cloth[k] for k in ('wx','wy','gust','wet')}
        # An on-frame canopy stamp is useful for late eyes only with the same
        # key, jitter, visit arm and visible roster. It does not certify the mask.
        source='RAD_CRYSTAL' if eye else None
        packet=by_tag['RAD_CANOPY'].get(f)
        if packet:
            state=by_tag['RAD_CANOPY_STATE'].get(f,{})
            require(packet['key']==v['key'] and packet['jitter']==v['jitter'] and
                    packet['rect']==v['primary'] and state.get('visible')=='1' and
                    state.get('rows')=='8922' and state.get('groups')=='22' and
                    packet['candidate']==str(int(walk['living'])),'Wrong depth view')
            if not eye:
                eye={k:packet[k] for k in ('f','key','sim','dt','eye','aim')}
                source='RAD_CANOPY'
        if eye:
            require(eye['key']==v['key'] and math.isfinite(float(eye['sim'])) and float(eye['sim'])>=0 and
                    abs(float(eye['dt'])-1/24)<.00005,'Simulation mismatch')
            # Only the aligned 204 origin is supported in this specific route.
            error=math.dist(finite(eye['eye'],3),finite(s['request']['xyz_cm'],3))
            angle=max(abs(math.remainder(a-b,360)) for a,b in
                      zip(finite(eye['aim'],3),finite(s['request']['direction'],2)))
            require(error<=.02 and angle<=.001,'Rendered camera differs from requested pose')
            s.update(error_cm=error,error_degrees=angle)
        s.update(submitted=eye,source=source)
    return queue


def inspect(path,folder=None):
    text=c.read(path)
    require(' -fps=24 ' in text and ' -Deterministic ' in text and
            'RAD_STOP pending=0' in text and 'RAD_DROP ' not in text,'Incomplete fixed capture')
    world=c.visit(text,need_groups=True)
    walk=route(text,world['living'])
    shots=witnesses(text,walk)
    if folder is not None:
        import struct
        require(len(list(folder.glob('ScreenShot*.png')))==len(shots),'Unexpected image count')
        for item in shots:
            with (folder/('ScreenShot%05d.png'%item['index'])).open('rb') as file:
                head=file.read(24)
            require(len(head)==24 and head[:8]==b'\x89PNG\r\n\x1a\n' and head[12:16]==b'IHDR'
                    and struct.unpack('>II',head[16:])==(1600,900),'Invalid screenshot header')
    return world,walk,shots


def overview(world,walk,shots):
    rows=world['groups']
    missing=[s['index'] for s in shots if not s['submitted']]
    return dict(crossing=walk['name'],third=walk['third'],living=world['living'],
                probes=walk['preflight']['probes'],display_groups=len(rows),
                unique_assets=len({r['mesh'] for r in rows.values()}),
                readiness_rows={k:r['csv_row'] for k,r in world['readiness']['events'].items()},
                forced_all_trees_triangles=[sum(int(r['n'])*r['geometry'][i][1] for r in rows.values())
                                            for i in range(4)],
                upward=[s for s in shots if s['view']==1],missing_submitted_eyes=missing,
                max_eye_error_cm=max((s['error_cm'] for s in shots if s['submitted']),default=None),
                max_aim_error_degrees=max((s['error_degrees'] for s in shots if s['submitted']),default=None),
                limit='Forced one-pass references before culling. No timing or visible geometry inference.')


def compare(stock,trial):
    a,x,u=inspect(stock)
    b,y,v=inspect(trial)
    x.pop('living')
    y.pop('living')
    c.same_world(a,b)
    groups=c.check_groups(a['groups'],b['groups'])
    require(x==y,'Different feet, traversal time, survey, direction or ecological record')
    require(u==v,'Different requested or submitted eye, frame, motion, lens, weather or temporal settings')
    missing=[s['index'] for s in u if not s['submitted']]
    return dict(crossing=x['name'],third=x['third'],groups=groups,probes=x['preflight']['probes'],
                frames=u,missing_submitted_eyes=missing,all_eyes_joined=not missing,
                limit='Matched fixed-step evidence only. Local camera requests do not fill missing renderer stamps. '
                      'No GPU timing, optical classification, light transport or continuous visibility proof.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('stock',type=Path)
    p.add_argument('trial',type=Path,nargs='?')
    p.add_argument('--images',type=Path)
    a=p.parse_args()
    require(not (a.images and a.trial),'Check each image folder separately')
    result=compare(a.stock,a.trial) if a.trial else overview(*inspect(a.stock,a.images))
    print(json.dumps(result,indent=2,allow_nan=False))

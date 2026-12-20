"""One unforced Coastal deer observation, shutter, escape and recovery.

Use a clean 24 Hz solo route log with -WildsAudit. No editor path is
required for approved play. Add --preview for a staged editor preview or
--paths to cross-check the corresponding -WildTravel editor samples.
The photo and actual LOD transitions still need visual inspection.
"""
import argparse
import math
from pathlib import Path
import re


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def family(key):
    def scramble(x):
        x = (x ^ (x >> 16)) * 0x7feb352d & 0xffffffff
        x = (x ^ (x >> 15)) * 0x846ca68b & 0xffffffff
        return x ^ (x >> 16)
    return tuple(scramble(key ^ scramble(i)) for i in (1,2,3))


def fields(text):
    return dict(re.findall(r'(\w+)=([^\s]+)',text))


def verify(text,key,preview=False,paths=False):
    require('LogExit: Exiting.' in text and not re.search(
        r'Fatal error|Ensure condition failed|: Error:|FIELD_PRINT ok=0|FIELD_FLOCK |FIELD_WALK ',text),
        'incomplete or forced run')
    ids = family(key)
    world = None
    on = photo = reaction = moving = recovered = False
    rows = []
    seen = {}
    lods = {}
    print_count = 0
    origin = None
    shutter = None
    checking = False
    neck = []
    approach = []
    closest = math.inf
    for line in text.splitlines():
        if paths and 'WILDS_PATH kind=8 ' in line:
            row = fields(line)
            if int(row['id']) in ids:
                tag = (int(row['id']),row['time'])
                require(tag not in seen and row['valid']=='1','bad herd sample')
                seen[tag] = tuple(map(float,row['xyz'].split(',')))
        elif 'WILDS_COASTAL ' in line:
            row = fields(line)
            if int(row['key'])!=key:
                require(not rows or recovered,'switched adult')
                continue
            require(int(row['member'])==ids[0] and int(row['preview'])==int(preview),'identity or mode')
            if world is None:
                world = row['world']
            require(re.fullmatch('[0-9a-fA-F]{32}',world) and int(world,16)>0 and row['world']==world,'travel')
            level,count = int(row['lod']),int(row['faces'])
            require(level in (0,1) and 0<count<=(50000,12000)[level] and
                    lods.setdefault(level,count)==count,'wrong render budget')
            if len(lods)==2:
                require(lods[0]>lods[1],'LOD order')
            x,y,z,t,rng,travel,watch,feed,bone = [float(row[k]) for k in
                ('x','y','z','t','range','travel','listen','feed','neck')]
            require(all(math.isfinite(v) for v in (x,y,z,t,rng,travel,watch,feed,bone)) and
                    0.<rng<5450. and 5.<bone<250. and
                    all(0.<=v<=1. for v in (travel,watch,feed)), 'invalid pose')
            if paths:
                require(all((k,row['t']) in seen for k in ids),'missing group member')
                point = seen[ids[0],row['t']]
                require(math.dist(point[:2],(x,y))<.04 and 62.<point[2]-z<86.,'detached from resident')
            if rows and not recovered:
                dt = t-rows[-1][0]
                require(0.<dt<=.065 and math.dist((x,y),rows[-1][1])<2000.*dt+2.,'discontinuity')
            rows.append((t,(x,y)))
            neck.append(bone)
            alarm = row['alarm']=='1'
            if not alarm and travel<.15 and feed>.12 and not reaction:
                approach.append((t,rng))
            if photo and not reaction:
                closest = min(closest,rng)
            if reaction and alarm and watch>.4:
                if origin is None:
                    origin = (x,y)
                if row['run']=='1' and travel>.4 and math.dist(origin,(x,y))>90.:
                    moving = True
            if moving and not alarm and travel<.06 and watch<.1 and feed>.12:
                recovered = True
        elif f'WILDS_STAG member={ids[0]} ' in line:
            active = fields(line)['active']=='1'
            require((active and not on and bool(rows)) or recovered,'lost rig or duplicate activation')
            on = active
        elif 'GENESIS_PHOTO position=' in line:
            require(rows and on and not reaction and shutter is None and approach,'shutter order')
            shutter = rows[-1][0]
        elif 'FIELD_CAMERA Checking photograph' in line:
            require(shutter is not None and not checking,'unpaired shutter')
            checking = True
        elif 'FIELD_PRINT ok=1 ' in line:
            require(checking and on and not reaction,'unpaired print')
            photo = True
            print_count += 1
        elif f'WILDS_HERD key={key} ' in line and 'escape=1 ' in line:
            row = fields(line)
            if not reaction:
                require(photo and rows and 0.<=float(row['clock'])-rows[-1][0]<=.16 and
                        float(row['duration'])>0.,'no connected approach')
                reaction = True
    require(recovered and print_count==1 and len(rows)>25 and max(neck)-min(neck)>.05,'no recovery')
    require(shutter-approach[0][0]>=.25 and approach[0][1]>2400. and
            closest<approach[0][1]-200.,'no early observation')
    return len(rows),lods


if __name__=='__main__':
    p = argparse.ArgumentParser()
    p.add_argument('log',type=Path)
    p.add_argument('--key',type=int,default=277067188)
    p.add_argument('--preview',action='store_true')
    p.add_argument('--paths',action='store_true')
    a = p.parse_args()
    print('PASS telemetry only',verify(a.log.read_text(encoding='utf-8',errors='replace'),
                                        a.key,a.preview,a.paths))

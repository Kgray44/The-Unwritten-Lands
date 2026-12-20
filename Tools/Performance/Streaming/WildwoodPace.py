"""O11 offline comparison for Core's clean RQ01. No launch or settings changes.

Use with a pair of closed logs, each bound by csvid to its own 1360-row CSV.
This can reject a comparison. It cannot certify view equality or sustained FPS.
"""
import argparse
import csv
import json
import math
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[3]))
from Tools import FrameAudit
from Tools.Performance.Qualification import Capture

# Pin the RQ01 sequence from Tests/Equipment/RadianceWalk.py at 3b9b9b7e.
# This is an acceptance check. Never generate or send game commands here.
BOOK = (205, 215, 250, 252, 254, 256, 259, 262, 264, 265, 410, 528)
EDGES = [(n, 'Genesis.BookRoute '+('Enter' if n in (250, 410, 528) else 'Down')) for n in BOOK]
EDGES += sorted((frame, 'Input.'+sign+'key '+key)
                for key, a, b in [('Y',993,994), ('LeftShift',1049,1136), ('W',1050,1090), ('S',1091,1135)]
                for sign, frame in (('+',a), ('-',b)))
WINDOWS = dict(before_wind=(958,992), wind=(993,1048), forward=(1049,1090),
               reversal=(1091,1136), release=(1137,1245), route=(958,1245))
MAIN = ('FrameTime','GPUTime','GameThreadTime','RenderThreadTime','RHIThreadTime')
DETAIL = ('GameThreadTime_CriticalPath','RenderThreadTime_CriticalPath',
          'RenderThreadIdle/GPUQuery','RenderThreadIdle/SwapBuffer',
          'GPU/ShadowDepths','GPU/ShadowProjection','GPU/TemporalSuperResolution',
          'GPU/VolumetricCloud','GPU/VolumetricCloudShadow','GPU/VolCloudReconstruction',
          'GPU/VolCloudComposeOverScene','GPU/SkyAtmosphere','GPU/SkyAtmosphereLUTs',
          'GPU/Fog','GPU/LumenScreenProbeGather','GPU/LumenReflections',
          'GPU/Translucency','GPU/Postprocessing','GPU/RenderDeferredLighting',
          'GPUMem/LocalUsedMB','GPUMem/LocalBudgetMB','PhysicalUsedMB',
          'RHI/DrawCalls','RHI/PrimitivesDrawn')
CONTEXT = (*FrameAudit.CONTEXT,'platform','buildversion','cpu','shaderplatform',
           'raytracing','targetframerate','vsyncenabled','streamingpoolsizemb')


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def single(pattern, text):
    found = re.findall(pattern, text)
    require(len(found)==1, 'Missing or ambiguous '+pattern.split('(')[0][:40])
    return found[0]


def route(text):
    require('LogExit: Exiting.' in text and not re.search(
        r'Fatal error|: Error:|Ensure condition|REGION_REJECT|MOTION_CONFLICT|MOTION_REQUEST|RAD_VIEW|RAD_STOP|PROVINCE_PHOTO|Screenshot saved',text,re.I),
        'Unclean log or visual run')
    edges = list(re.finditer(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',text))
    require([(int(m[2]),m[1]) for m in edges]==EDGES, 'Unexpected input schedule')
    # UE log frame prefixes wrap. The two bracketing input events are only 465 rows apart.
    def index(pos):
        return int(single(r'\]\[\s*(\d+)\]',text[text.rfind('\n',0,pos)+1:pos]))
    left,right = edges[11].start(),edges[12].start()
    a,b = index(left),index(right)
    require((b-a)%1000==993-528, 'Broken frame anchors')
    forest = single(r'WILDWOOD_FOREST digest=845b1ddb (trees=\d+ bodies=\d+ outside=\d+ groups=\d+ ids=\w+)', text)
    snap = single(r'WILDWOOD_CANOPY (parents=\d+ snapshot=\w+)',text)
    floor = single(r'WILDWOOD_FLOOR (roots=\d+ outside=\d+ trunks=\d+ lupines=\d+ faces=\d+ patches=\d+)',text)
    require('UPLANDS digest=845b1ddb ' in text and 'VERDANT_ARRIVAL placed=1 fallback=0' in text,
            'Wrong valley or failed arrival')
    for tag in ('WILDWOOD_FLOOR ', 'WILDWOOD_LITTER bound=1 '):
        pos=text.find(tag)
        require(text.count(tag)==1 and 0<pos<right and (pos<left or 528+(index(pos)-a)%1000<958),
                'Unsettled '+tag.strip())
    wind=single(r'GENESIS_WIND (rising=1 air=[\d.]+ sea=[\d.]+)',text)
    require(right<text.index('GENESIS_WIND '+wind)<edges[14].start(),'Wrong wind edge')
    quality=re.findall(r'Applying CVar settings from Section \[(\w+Quality@\w+)\]',text)
    require({'ShadowQuality','EffectsQuality','GlobalIlluminationQuality','PostProcessQuality'}
            <= {s.split('@')[0] for s in quality}, 'Unrecorded quality groups')
    sites=tuple(re.findall(r'WILDWOOD_SITE (code=\d+ id=\d+ xy=\S+ z=\S+)',text))
    return single(r'Metadata set : csvid="([A-Fa-f0-9]{32})"',text).upper(), (forest,snap,floor,wind,sites,tuple(quality))


def switches(cmd, controls, *, edges=EDGES, frames=1360, queries=()):
    items={}
    for raw in re.split(r'\s+-',' '+cmd.lstrip())[1:]:
        name,_,value=raw.partition('=')
        key=name.lower().strip('"')
        require(key not in items, 'Repeated command switch')
        items[key]=value.strip().strip('"')
    require('csvgpustats' in items and items.get('csvcategories','').lower()=='gpumem','Missing GPU groups')
    setup=[s.strip().lower() for s in items.get('execcmds','').split(',') if s.strip().lower() not in queries]
    profile=f'csvprofile frames={frames}'
    require(setup in ([profile],['disableallscreenmessages',profile]),'Unexpected startup commands')
    require(items.get('csvexeccmds')==','.join(f'{n}:{key}' for n,key in edges),'Mismatched CSV command')
    require(not any(k.startswith(('motion','radiancereview','trace','csvstatcounts','statnamedevents',
                                 'dumpgpu','profilegpu','highresshot','radiancescale','radiancefield'))
                    for k in items),'Timing contaminated by another diagnostic')
    fixed=any(k.startswith(('deterministic','benchmark','fixed','usefixed','fps','usetimestep')) for k in items)
    require(controls or not fixed,'Fixed-step capture excluded from pacing')
    for k in ('abslog','userdir','log'):
        items.pop(k,None)
    return items, fixed


def metadata(path):
    # Capture.read_csv has already verified a single final header and trailer.
    with path.open('rb') as f:
        f.seek(max(0,path.stat().st_size-65536))
        tail=f.read().splitlines()
    row=next(csv.reader([tail[-1].decode('utf-8')]))
    require(row[0]=='[HasHeaderRowAtEnd]', 'Unbounded or missing trailer')
    pairs={}
    for i,key in enumerate(row):
        name=key.lower().strip('[]')
        if key.lower()=='[commandline]':
            break
        if key.startswith('[') and key.endswith(']') and name in (*CONTEXT,'starttimestamp','endtimestamp'):
            require(name not in pairs and i+1<len(row), 'Ambiguous metadata')
            pairs[name]=row[i+1]
    require(all(pairs.get(k) for k in CONTEXT), 'Missing device or output context')
    interval=tuple(int(pairs.pop(k,'0')) for k in ('starttimestamp','endtimestamp'))
    require(0<interval[0]<interval[1], 'Missing closed capture interval')
    return pairs,interval


def inspect(log, path, controls):
    require(log.stat().st_size<=8<<20,'Use a bounded route log')
    text=log.read_text(encoding='utf-8',errors='replace')
    ident,world=route(text)
    cmds=[]
    header,rows,_=Capture.read_csv(path,expected_id=ident,check_command=lambda c: cmds.append(switches(c,controls)))
    require(len(rows)==1360 and len(cmds)==1,'Expected one complete RQ01')
    observed=[(i,cmd) for i,row in enumerate(rows,1) for cmd in re.findall(r'CsvExecCommand : ([^#;]+)',row[0])]
    require(observed==EDGES,'Wrong CSV input edges')
    cfg,span=metadata(path)
    motion=text.split('CsvExecCommand : Input.+key LeftShift"',1)[1].split('CsvExecCommand : Input.-key LeftShift"',1)[0]
    movement=tuple(re.findall(r'FindFloor: BP_ThirdPersonCharacter.*?location ([^\r\n]+)',motion))
    require(controls or not movement, 'Verbose floor logging in timing arm')
    return dict(ident=ident,world=world,config=cfg,span=span,args=cmds[0][0],fixed=cmds[0][1],
                header=header,rows=rows,movement=movement)


def values(header,rows,key):
    if key not in header:
        return [None]*len(rows)
    require(header.count(key)==1, 'Ambiguous '+key)
    col=header.index(key)
    data=[]
    for row in rows:
        value=float(row[col]) if len(row)>col and row[col] else 0.
        require(math.isfinite(value) and value>=0, 'Invalid '+key)
        data.append(value or None)
    return data


def phase(header,rows):
    samples={k:values(header,rows,k) for k in MAIN}
    require(all(all(v) for v in samples.values()),'Incomplete frame or thread samples')
    frame=samples['FrameTime']
    run=worst=0
    for x in frame:
        run=run+1 if x>1000/60 else 0
        worst=max(worst,run)
    return dict(frames=Capture.pace(frame,60),
                over_30Hz=sum(x>1000/30 for x in frame),
                longest_miss=worst,excess_ms=round(math.fsum(max(0,x-1000/60) for x in frame),4),
                threads={k:FrameAudit.summary(samples[k]) for k in MAIN[1:]})


def report(arm,windows=WINDOWS):
    h,rows=arm['header'],arm['rows']
    start,end=windows['route']
    active=rows[start-1:end]
    detail={k:values(h,active,k) for k in DETAIL}
    used,budget=(detail['GPUMem/'+k+'MB'] for k in ('LocalUsed','LocalBudget'))
    ratios=[u/b for u,b in zip(used,budget) if u and b]
    return dict(phases={key:phase(h,rows[lo-1:hi]) for key,(lo,hi) in windows.items()},
                scopes={k:FrameAudit.summary([x for x in v if x]) for k,v in detail.items()},
                usage_to_budget=FrameAudit.summary(ratios))


def compare(a,b,treatment=(),controls=False):
    require(a['ident']!=b['ident'] and max(a['span'][0],b['span'][0])>min(a['span'][1],b['span'][1]),
            'Reused capture or time overlap')
    for key in ('world','config','fixed','movement'):
        require(a[key]==b[key], 'Mismatched '+key)
    changes={k for k in a['args'].keys() | b['args'].keys() if a['args'].get(k)!=b['args'].get(k)}
    require(not any(re.search('percent|pixel|resolution|screen|scale|dynamic|raster',k) for k in changes),
            'Keep runtime resolution and scale unchanged')
    require(all(re.fullmatch(r'(?:no)?radiance\w+',t,re.I) for t in treatment)
            and changes=={k.lower() for k in treatment}, 'Unexpected treatment or settings change')
    require(controls or not a['fixed'], 'Fixed-step diagnostics cannot qualify cadence')
    cfg=a['config']
    result=dict(control_checks='PASS',clock='fixed' if a['fixed'] else 'no fixed-step switch detected',
                system_resolution=[cfg['systemresolution.resx'],cfg['systemresolution.resy']],
                quality=a['world'][-1],mode='control checks only' if controls else 'engine intervals',
                travel='matching floor samples' if a['movement'] else 'unverified',
                sustainment='NOT RUN',primary_pixels='unverified')
    if not controls:
        left,right=report(a),report(b)
        result.update(control=left,trial=right)
        result['trial_minus_control']={}
        for name in WINDOWS:
            x,y=(side['phases'][name] for side in (left,right))
            diff={k:round(y['frames'][k]-x['frames'][k],5)
                  for k in ('median','p95','p99','maximum','elapsed_s','over_budget','over_50_ms')}
            diff.update({k+'_p95':round(y['threads'][k]['p95']-x['threads'][k]['p95'],5) for k in MAIN[1:]})
            result['trial_minus_control'][name]=diff
        result['qualification']='descriptive only, verify build, raster, poses, exposure, background load and power separately'
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('control_log',type=Path)
    p.add_argument('control_csv',type=Path)
    p.add_argument('trial_log',type=Path)
    p.add_argument('trial_csv',type=Path)
    p.add_argument('--controls-only',action='store_true')
    p.add_argument('--treatment',action='append',default=[],help='one deliberately differing Radiance switch, no dash')
    args=p.parse_args()
    try:
        print(json.dumps(compare(inspect(args.control_log,args.control_csv,args.controls_only),
                                 inspect(args.trial_log,args.trial_csv,args.controls_only),
                                 args.treatment,args.controls_only),indent=2))
    except (ValueError,OSError,csv.Error) as err:
        p.error(str(err))

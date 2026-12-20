"""Offline Radiance II stationary pair. Keep the RQ01 walk separate."""
import argparse
import json
import math
from pathlib import Path
import re

import WildwoodPace as w

# Core's ordinary spawn. No preset, photography, turn, weather selection or walk.
WINDOWS={'route':(1617,2048),'early':(1617,1760),'middle':(1761,1904),'late':(1905,2048)}
QUERIES=('t.maxfps','r.vsync','r.dynamicres.operationmode','r.screenpercentage',
         'r.secondaryscreenpercentage.gameviewport','rhi.syncinterval','sg.resolutionquality',
         'r.vsynceditor','r.gpucsvstatsenabled','r.shadow.virtual.enable',
         'sg.shadowquality','sg.effectsquality','sg.postprocessquality')
TRIALS=('radianceshafts','radiancecloudshadow','radiancegold','radianceshoulder','radianceair')
ARMS={(): 'control', TRIALS[:1]:'shafts', TRIALS[1:2]:'cloud_shadow',
      TRIALS[:2]:'both', TRIALS:'combined', TRIALS+('radianceforest',):'adaptive',
      ('noradianceforest',):'off'}
require=w.require


def controls(text):
    require('LogExit: Exiting.' in text and not re.search(
        r'Fatal error|Ensure condition|: Error:|REGION_REJECT|MOTION_REQUEST|RAD_(?:FIELD|VIEW|STOP)'
        r'|GENESIS_FACE selected=|GENESIS_WIND rising=|Screenshot saved|FindFloor: BP_',text,re.I),
        'Not a closed ordinary stationary visit')
    matches=list(re.finditer(r'CsvExecCommand : ([^"\r\n]+)" \[Frame (\d+)\]',text))
    edges=[(int(m[2]),m[1]) for m in matches]
    evening=edges[12:14]==[(581,'Input.+key T'),(584,'Input.-key T')]
    queries=edges[14 if evening else 12:]
    require(edges[:12]==w.EDGES[:12] and [(n,k.lower()) for n,k in queries]==list(enumerate(QUERIES[:5],1450)),
            'Only the Wildwood menu and read-only queries before sampling are allowed')
    require('UPLANDS digest=845b1ddb ' in text and 'VERDANT_ARRIVAL placed=1 fallback=0' in text,
            'Missing Wildwood arrival')
    ids=w.single(r'WILDWOOD_FOREST digest=845b1ddb (trees=\d+ bodies=\d+ outside=\d+ groups=\d+ ids=\w+)',text)
    canopy=w.single(r'WILDWOOD_CANOPY (parents=\d+ snapshot=\w+)',text)
    floor=w.single(r'WILDWOOD_FLOOR (roots=\d+ outside=\d+ trunks=\d+ lupines=\d+ faces=\d+ patches=\d+)',text)
    require(text.count('WILDWOOD_LITTER bound=')==1 and 'WILDWOOD_LITTER bound=1 ' in text,'Litter unavailable')
    # A short [000..999] UE prefix can wrap twice. Use bracketing input/query
    # positions and the capture stop, accepting only unambiguous pre-window work.
    def frame(pos):
        return int(w.single(r'\]\[\s*(\d+)\]',text[text.rfind('\n',0,pos)+1:pos]))
    anchors=[(m.start(),int(m[2])) for m in matches]
    require('Capture Stop requested' in text or 'Capture Ending' in text,'Missing capture stop')
    end=text.index('Capture Stop requested') if 'Capture Stop requested' in text else text.index('Capture Ending')
    anchors.append((end,2100))
    offset=(frame(anchors[0][0])-anchors[0][1])%1000
    require(all((frame(pos)-n)%1000==offset for pos,n in anchors),'Frame anchor misalignment')
    ready=[]
    light='day'
    gates=['WILDWOOD_FLOOR ', 'WILDWOOD_LITTER bound=1 ']
    if evening:
        light=w.single(r'GENESIS_LIGHT (evening=1 pitch=[\d.-]+ yaw=[\d.-]+)',text)
        require(text.index('GENESIS_LIGHT '+light)>matches[12].start(), 'Stale evening marker')
        gates.append('GENESIS_LIGHT '+light)
    else:
        require('GENESIS_LIGHT evening=1' not in text, 'Unrequested lighting change')
    for tag in gates:
        pos=text.index(tag)
        require(anchors[0][0]<pos<end, 'Readiness outside capture')
        lo=max(n for p,n in anchors if p<pos)
        hi=min(n for p,n in anchors if p>pos)
        candidates=list(range(lo+(frame(pos)-offset-lo)%1000,hi+1,1000))
        require(candidates and max(candidates)<1617,'Late or ambiguous '+tag.strip())
        ready.append(candidates)
    settings={}
    for key in QUERIES:
        pattern=r'\]\s*'+re.escape(key)+r'\s*=\s*"([^"]+)"\s+LastSetBy:\s*(\w+)'
        found=re.findall(pattern,text,re.I)
        if found:
            require(len(set(found))==1 and math.isfinite(float(found[0][0])),'Conflicting '+key)
            settings[key]=(float(found[0][0]),found[0][1])
    require(all(k.lower() in settings for _,k in queries), 'Missing requested readout')
    groups=tuple(re.findall(r'Applying CVar settings from Section \[(\w+Quality@\w+)\]',text))
    require(any(g.startswith('ShadowQuality@') for g in groups),'Missing scalability settings')
    return dict(world=(ids,canopy,floor,light,groups),edges=edges,settings=settings,ready=ready,
                ident=w.single(r'Metadata set : csvid="([A-Fa-f0-9]{32})"',text).upper())


def visit(log,path):
    require(log.stat().st_size<=8<<20,'Use a bounded route log')
    arm=controls(log.read_text(encoding='utf-8',errors='replace'))
    args=[]
    def command(cmd):
        values,_=w.switches(cmd,False,edges=arm['edges'],frames=2100,queries=QUERIES)
        require('exitaftercsvprofiling' in values and values.get('resx')=='1600' and
                values.get('resy')=='900' and 'renderoffscreen' in values, 'Wrong exit, display or route')
        flags=tuple(k for k in (*TRIALS,'radianceforest','noradianceforest') if k in values)
        require(flags in ARMS and all(values[k]=='' for k in flags),'Unexpected lighting arm')
        arm['label']=ARMS[flags]
        for key in flags:
            del values[key]
        args.append(values)
    header,rows,_=w.Capture.read_csv(path,expected_id=arm['ident'],check_command=command)
    require(len(rows)==2100 and len(args)==1,'Incomplete stationary profile')
    actual=[(n,c) for n,row in enumerate(rows,1) for c in re.findall(r'CsvExecCommand : ([^#;]+)',row[0])]
    require(actual==arm['edges'], 'Unmatched CSV commands')
    cfg,span=w.metadata(path)
    require((cfg['systemresolution.resx'],cfg['systemresolution.resy'])==('1600','900'),'Unexpected system resolution')
    sync=arm['settings'].get('r.vsync')
    require(not sync or sync[0]==float(cfg['vsyncenabled']),'VSync changed since capture start')
    arm.update(args=args[0],header=header,rows=rows,config=cfg,span=span)
    return arm


def compare(a,b):
    require(a['ident']!=b['ident'] and max(a['span'][0],b['span'][0])>min(a['span'][1],b['span'][1]),
            'Reused or overlapping profiles')
    for k in ('world','settings','edges','config','args'):
        require(a[k]==b[k],'Different '+k)
    x,y=w.report(a,WINDOWS),w.report(b,WINDOWS)
    delta={}
    for key in WINDOWS:
        left,right=x['phases'][key],y['phases'][key]
        fields=('median','p95','p99','maximum','elapsed_s','over_budget','over_33_3_ms','over_50_ms')
        diff={f:round(right['frames'][f]-left['frames'][f],5) for f in fields}
        diff.update({k+'_p95':round(right['threads'][k]['p95']-left['threads'][k]['p95'],5) for k in w.MAIN[1:]})
        delta[key]=diff
    return dict(rows=[1617,2048],requested=[a['label'],b['label']],readiness=[a['ready'],b['ready']],
                light=a['world'][-2],quality=a['world'][-1],system_resolution=[1600,900],readouts=a['settings'],
                t_max_fps=a['settings'].get('t.maxfps','unknown'),
                vsync_at_start=a['config']['vsyncenabled'],metadata_target_only=a['config']['targetframerate'],
                primary_pixels='unverified',sustainment='NOT RUN',
                status='descriptive engine intervals only, verify treatment, power, build, raster and background independently',
                left=x,right=y,right_minus_left=delta)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('inputs',nargs=4,type=Path,metavar='path',help='A.log A.csv B.log B.csv')
    a,acsv,b,bcsv=p.parse_args().inputs
    print(json.dumps(compare(visit(a,acsv),visit(b,bcsv)),indent=2))

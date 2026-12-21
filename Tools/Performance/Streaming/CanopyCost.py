"""Living Canopy A97, closed Wildwood 204 evidence only. No engine or state writes."""
import argparse
from collections import Counter
import json
import math
from pathlib import Path
import re

import CrystalMotion as motion
import CrystalPace as pace

w = pace.w
require = w.require
# 62712fb4 Canopy101, three approved aliases, ordinary and hillside, respectively.
CROWNS = (('Pennon',399,1327,(24128,6685,2371,436)), ('Drape',396,1524,(25566,7197,2527,452)),
          ('Saddle',388,1468,(25176,7086,2544,464)))
SLOTS = (404,405,406,407,10001,10002)
TIMERS = {
    'island':'GENESIS_ISLAND digest=845b1ddb ', 'forest':'WILDWOOD_FOREST digest=845b1ddb ',
    'landed':'WOODLAND_LANDED ', 'arrival':'VERDANT_ARRIVAL placed=1 fallback=0 ',
    'input':'WOODLAND_INPUT ', 'plan':'WOODLAND_PLAN ready=1 complete=1 ',
    'offers':'WOODLAND_OFFERS ', 'young':'WOODLAND_YOUNG_READY ', 'nursery_worker':'WOODLAND_NURSERY ',
    'nursery':'WOODLAND_NURSERY_READY complete=1 ', 'bank':'WOODLAND_BANK complete=1 ',
    'fringe_worker':'WOODLAND_FRINGE ', 'fringe':'WOODLAND_FRINGE_READY complete=1 ',
    'floor':'WILDWOOD_FLOOR ', 'landscape':'LANDSCAPE ready trees=8594 ', 'litter':'WILDWOOD_LITTER bound=1 ',
}
COUNTERS = ('RHI/DrawCalls','RHI/PrimitivesDrawn','DrawCall/Basepass','DrawCall/Prepass',
            'DrawCall/ShadowDepths','DrawCall/RenderVelocities','GPU/DistanceFieldShadows',
            'GPU/HZB','GPU/BeginOcclusionTests','GPU/RenderDeferredLighting','GPU/VolumetricCloud',
            'GPUMem/SystemUsedMB','GPUMem/SystemBudgetMB')
MISSING = ('first visible pixel','upload fence','HISM chosen LODs','masked overdraw','WPO-only cost',
           'shadow page invalidations','tree-only residency','HWRT acceleration structures','present cadence')


def number(x):
    n=float(x)
    require(math.isfinite(n) and n>=0,'Bad nonnegative quantity')
    return n


def fields(line):
    pairs=re.findall(r'(?:^|\s)(\w+)=([^\s]+)',line)
    require(pairs and len(dict(pairs))==len(pairs),'Missing or duplicated fields')
    return dict(pairs)


def timing(text):
    """Resolve 3-digit frame wraps using adjacent CSV events, including the end marker."""
    count=int(w.single(r'(?i)LogInit: Command Line: [^\r\n]*?csvprofile frames=(\d+)',text))
    edges=[(m.start(),int(m[2]),m[1]) for m in re.finditer(pace.COMMAND,text)]
    require([(i,k) for _,i,k in edges[:12]]==w.EDGES[:12],'Wrong menu sequence')
    if any(k=='Genesis.BookRoute TimedWalk' for _,_,k in edges):
        import PaceEdges
        pulse=PaceEdges.records(text,[(n,k) for _,n,k in edges],pace.clock,pace.QUERIES)
        edges.pop()  # First pulse and BookRoute invocation share row 951.
        edges.extend((p,n,'Input.+key W' if i==0 else 'pulse') for i,(p,n) in enumerate(pulse['anchors']))
    stop=text.find('Capture Stop requested')
    require(stop>edges[-1][0] and text.count('Capture Stop requested')==1,'Open capture')
    edges.append((stop,count,'stop'))
    require(all(b[1]>a[1] for a,b in zip(edges,edges[1:])),'Ambiguous event order')
    shifts={(pace.clock(text,p)[1]-n)%1000 for p,n,_ in edges}
    require(len(shifts)==1,'CSV event clock changed')
    shift=shifts.pop()
    events={}
    for k,tag in TIMERS.items():
        pos=text.find(tag)
        require(text.count(tag)==1 and edges[0][0]<pos<stop,'Missing or repeated '+k)
        low=max(n for p,n,_ in edges if p<pos)
        high=min(n for p,n,_ in edges if p>pos)
        stamp,index=pace.clock(text,pos)
        row=low+(index-shift-low)%1000
        require(row<=high<row+1000,'Ambiguous wrap '+k)
        events[k]=(row, stamp, fields(text[text.rfind('\n',0,pos)+1:text.index('\n',pos)]))
    row0,t0,gate=events['input']
    landed=events['landed'][2]
    require(gate['id']==landed['id'] and gate['restore']==landed['restore']=='0'
            and int(gate['frame'])==row0+shift, 'Not one fresh visit')
    require(max(events[k][0] for k in ('island','forest'))<=events['landed'][0]<=events['arrival'][0]<=row0,
            'Invalid arrival order')
    out={}
    for k,(row,t,record) in events.items():
        ms={a:number(x) for a,x in record.items() if a.endswith('_ms')}
        out[k]=dict(csv_row=row,from_input_wall_ms=round((t-t0).total_seconds()*1000,3),timers=ms)
    require(all(k in out['forest']['timers'] for k in ('placement_ms','assets_ms','groups_ms','bodies_ms'))
            and 'collision_ms' in out['island']['timers'] and 'submit_ms' in out['landscape']['timers'],
            'Missing generation or registration timers')
    last=max(out,key=lambda k:(out[k]['csv_row'],out[k]['from_input_wall_ms'],k=='landscape'))
    down=[n for _,n,k in edges if k=='Input.+key W']
    return dict(events=out, last_marker=last, last_row=out[last]['csv_row'],
                rows_from_walk=out[last]['csv_row']-down[0] if len(down)==1 else None,
                limit='Mixed and overlapping timers. Last observed CPU marker only.')


def crowns(living):
    prefix='SM_Living_' if living else 'SM_Canopy_'
    return {key:(prefix+name,(a,b)[j//3],tris)
            for j,key in enumerate(SLOTS) for name,a,b,tris in [CROWNS[j%3]]}


def registered(text,living):
    trees=crowns(living)
    require('WILDWOOD_CROWNS fallback=' not in text and 'WILDWOOD_ART rejected=' not in text,
            'Mesh fallback')
    rows=re.findall(r'WILDWOOD_CROWNS slot=(\d+) mesh=(\w+) count=(\d+)',text)
    require([(int(i),name,int(n)) for i,name,n in rows]==[(i,*trees[k][:2]) for i,k in enumerate(SLOTS[:3])],
            'Missing ordinary crown or unexpected mesh')
    hills=[(mesh,int(n)) for mesh,n in re.findall(r'WILDWOOD_HILLSIDE mesh=(\w+) count=(\d+)',text)]
    require(len(hills)==7 and all(trees[k][:2] in hills for k in SLOTS[3:]),'Partial slope replacement')
    forms=[(int(k),mesh,int(n)) for k,mesh,n in re.findall(r'WILDWOOD_FORM code=(\d+) mesh=(\w+) count=(\d+)',text)]
    require(len(forms)==13 and [n for k,_,n in forms if k==101]==[1183],'Missing parent')
    others=[(mesh,n) for k,mesh,n in forms if k!=101]+[r for r in hills if r not in [trees[k][:2] for k in SLOTS[3:]]]
    require(len(others)==16 and sum(n for _,n in others)==3420
            and all(n>0 and not mesh.startswith(('SM_Living_','SM_Canopy_')) for mesh,n in others),
            'Mixed selection or extra alias')
    return sorted(others), [sum(n*tris[i] for _,n,tris in trees.values()) for i in range(4)]


def audit(text,living,others):
    rows={}
    trees=crowns(living)
    for line in re.findall(r'\bO11_CANOPY ([^\r\n]+)',text):
        r=fields(line)
        k=int(r['key'])
        require(k not in rows and r['seed']=='204' and r['version']=='2' and r['read']==r['n']
                and int(r['n'])>0 and r['same']==r['shadow']==r['wpo']=='1' and r['collision']=='0'
                and r['tiers']=='4' and r['nanite'] in ('0','1') and r['parent']
                and re.fullmatch('[0-9a-fA-F]{8}',r['pose']), 'Invalid registered group')
        require(r['stop']=='14500' and r['fade']=='28000,35000' and number(r['scale'])==.72
                and number(r['bounds'])==1.08,'Non-stock component policy')
        for name in ('extent','lo','hi'):
            values=[number(v) for v in r[name].split(',')]
            require(len(values)==3 and (name!='extent' or min(values)>0),'Invalid bounds')
        tiers=[]
        for tier in r['geometry'].split('|'):
            v,t,s,h=tier.split(',')
            require(min(int(v),int(t))>0 and s=='1','Empty or multi-section tier')
            tiers.append((int(v),int(t),int(s),number(h)))
        require(len(tiers)==4 and all(a[3]>b[3] for a,b in zip(tiers,tiers[1:])),'Invalid LOD chain')
        r['geometry']=tiers
        require((r['code']=='101')==(k in trees),'Wrong display key')
        if k in trees:
            mesh,n,tris=trees[k]
            require((r['mesh'],int(r['n']),tuple(x[1] for x in tiers))==(mesh,n,tris),'Wrong spruce tier')
        rows[k]=r
    require(len(rows)==22 and sorted((r['mesh'],int(r['n'])) for k,r in rows.items() if k not in trees)==others,
            'Incomplete HISM receipt')
    return rows


def check_groups(a,b):
    require(set(a)==set(b) and len(a)==22,'Missing groups')
    extents={}
    for k,x in a.items():
        y=b[k]
        allow={'mesh','extent'} if k in SLOTS else set()
        require({f for f in x.keys()|y.keys() if x.get(f)!=y.get(f)}<=allow,
                'Transform, tier or state changed at '+str(k))
        if k in SLOTS:
            require(x['mesh']!=y['mesh'],'Unchanged candidate')
            extents[k]=dict(stock_cm=x['extent'],candidate_cm=y['extent'],lo_cm=x['lo'],hi_cm=x['hi'])
    return dict(ordered_pose_crc_pairs=22,changed_groups=6,extent_review=extents,
                limit='Asset bounds may move LOD transitions. No GPU cull, swept wind or residency proof.')


def visit(text, *, need_groups=False):
    require(text.count('LogExit: Exiting.')==1 and not re.search(
        r'Fatal error|Ensure condition|: Error:|REGION_REJECT|RAD_CANOPY_DROP|WOODLAND_COMPETITION ',text),
        'Open visit, other treatment or failed review')
    cmd=w.single(r'LogInit: Command Line: ([^\r\n]+)',text)
    flags=re.findall(r'(?:^|\s)-(livingcanopy|o11canopyaudit)(?=\s|=|$)(\S*)',cmd,re.I)
    names={k.lower() for k,_ in flags}
    require(len(names)==len(flags) and not any(value for _,value in flags),'Ambiguous canopy flag')
    living='livingcanopy' in names
    require(re.findall(r'\bWOODLAND_LIVING active=(\d+)\b',text)==(['1'] if living else []),
            'Requested replacement did not activate')
    require(text.count('WOODLAND_SEATS total=8922 missing=0')==1,'Missing accepted seats')
    for marker in ('WILDWOOD_BELT version=2 original=1608 added=7314 hillside=6268 bodies=8594 ids=2f28620e5b94821d',
                   'WOODLAND_CANOPY complete=1 ordinary=1183 hillside=4319',
                   'WILDWOOD_FOREST digest=845b1ddb trees=8922 bodies=8594 outside=8598 groups=13 ids=2f28620e5b94821d ',
                   'WILDWOOD_CANOPY parents=8922 snapshot=7a44f0a524e30890 ',
                   'WOODLAND_BOUGHS active=1 spruce=3 maple=5 birch=3 sunleaf=1',
                   'WILDWOOD_WIND flex=1.000 materials=13 distance_m=145.0',
                   'WILDWOOD_FLOOR roots=16135 outside=15395 trunks=8594 lupines=120 faces=48150 patches=48'):
        require(text.count(marker)==1,'Wrong visit or changed control '+marker.split()[0])
    ids={name:w.single(r'\bWOODLAND_'+name+r' [^\r\n]*? ids=([0-9a-f]{16})\b',text)
         for name in ('MIDSTORY','NURSERY','BANK','FRINGE')}
    quality=re.findall(r'Applying CVar settings from Section \[(\w+Quality@\w+)\]',text)
    for group in ('Foliage','Shadow','ViewDistance'):
        require(any(s.startswith(group+'Quality@') for s in quality),'Missing '+group+' scalability')
    others,triangles=registered(text,living)
    enabled='o11canopyaudit' in names
    require(enabled==('O11_CANOPY ' in text) and (enabled or not need_groups),'Need -O11CanopyAudit on both visits')
    rows=audit(text,living,others) if enabled else {}
    return dict(living=living,quality=quality,other_displays=others,young_ids=ids,
                groups=rows,display_count=22,instances=8922,physical_bodies=8594,
                spruce=5502,forced_spruce_triangles=triangles,readiness=timing(text),
                limits=MISSING,triangles_note='All six groups forced to one tier, pre-cull, one pass. No observed draws.')


def same_world(a,b):
    require(not a['living'] and b['living'],'Need stock then all six A97 groups')
    for k in ('quality','other_displays','young_ids','forced_spruce_triangles'):
        require(a[k]==b[k],'Different '+k)


def read(path):
    require(path.stat().st_size<=32<<20,'Use one bounded diagnostic log')
    return path.read_text(encoding='utf-8',errors='replace')


def visual(text,api):
    result=visit(text)
    require('RAD_CANOPY_STATE ' not in text and 'RAD_CANOPY ' not in text and
            text.count('RAD_STOP pending=0')==1,'Keep depth and ordinary visual evidence separate')
    commands=[(int(n),k) for k,n in re.findall(pace.COMMAND,text)]
    shots=(792,873,940,1027,1090,1132,1195,1240,1288,1340,1388,1440,1490)
    expected=w.EDGES[:12]+sorted([(f,'Shot') for f in shots]+[
        (951,'Input.+key W'),(1002,'Input.+key V'),(1003,'Input.-key V'),(1218,'Input.-key W'),
        (1312,'Genesis.BookRoute ForestLight'),(1400,'Genesis.BookRoute Across')])
    require(commands==expected,'Different 24 Hz ForestLight route')
    traces=re.findall(r'\]\[\s*(\d+)\]LogCore: Display: Tracing Screenshot "ScreenShot(\d+)" taken with size: (\d+) x (\d+)',text)
    require([(int(p),int(i),int(x),int(y)) for p,i,x,y in traces]==[
            ((f+1)%1000,i,1600,900) for i,f in enumerate(shots)],'Wrong shot order, frame or dimensions')
    reader,cape=api
    views,_,_,buffers,drops=reader.parse(text.splitlines())
    require(not drops,'Dropped review')
    frames=range(951,1342)
    host=cape.records(text,'MOTION_HOST',frames)
    cloth=cape.records(text,'MOTION_CLOTH',frames)
    key,raster=motion.raster(frames,views,buffers,reader)
    walk=motion.verify_walk(text,24,range(951,1295),host)
    controls=[]
    for f in frames:
        view=views[f,key]
        controls.append(tuple(host[f][k] for k in ('view','first','kit','vx','vy','yaw'))+
                        tuple(cloth[f][k] for k in ('wx','wy','gust','wet','pack'))+
                        tuple(view[k] for k in ('fov','jitter','cut','blur','blurQuality','evBias','dofQuality')))
    require(raster['output']==(1600,900) and not {1091,1341}.intersection(raster['cuts']),'Bad shot raster')
    anchors={str(i):dict(csv=shots[i],view=shots[i]+1,host=host[shots[i]+1],
                         exposure=number(views[shots[i]+1,key]['exposure'])) for i in (4,9)}
    result.update(walk=walk,raster=raster,anchors=anchors,pacing='EXCLUDED, fixed simulation and screenshots')
    return result,controls


def visuals(paths,api):
    require(len(paths) in (1,2),'Expected one archive or two diagnostics')
    a,ma=visual(read(paths[0]),api)
    if len(paths)==1:
        return a
    b,mb=visual(read(paths[1]),api)
    same_world(a,b)
    require(ma==mb and a['raster']==b['raster'],'Differences in motion, wind or lens')
    verified=check_groups(a['groups'],b['groups'])
    return dict(stock=a,candidate=b,verified=verified,
                limit='Host velocities and yaw matched. Absolute camera poses need the separate depth pass.')


def submission(header,rows,lo,hi):
    data=rows[lo-1:hi]
    result={k:pace.series(header,data,k,lo) for k in COUNTERS}
    budget=w.values(header,data,'GPUMem/LocalBudgetMB')
    used=w.values(header,data,'GPUMem/LocalUsedMB')
    result['min_same_row_local_headroom_MB']=min((a-b for a,b in zip(budget,used) if a and b),default=None)
    return result


def observe(text,header,rows,arm):
    world=visit(text)
    require(not world['groups'],'Audit work contaminates clean timing')
    require(world['readiness']['last_row']<=len(rows),'Uncaptured final marker')
    for k,v in arm['phases'].items():
        v['submission']=submission(header,rows,*v['rows'])
    # Include all arrival markers even if the material binds after walking starts.
    ready={k:v['csv_row'] for k,v in world['readiness']['events'].items()}
    arm['arrival']=pace.transition(header,rows,ready)
    arm['readiness_overlaps_walk']=max(ready.values())>=arm['edges'][0]
    return world


def realtime(stock,candidate,clocked=False):
    a=pace.visit(*stock,observe=observe,clocked=clocked)
    b=pace.visit(*candidate,living=True,observe=observe,clocked=clocked)
    same_world(a['observation'],b['observation'])
    require(a['ident']!=b['ident'] and max(a['span'][0],b['span'][0])>min(a['span'][1],b['span'][1]),
            'Reused or overlapping capture')
    for field in ('device','requested','output','settings','quality','forest','floor','canopy'):
        require(a[field]==b[field],'Different '+field)
    veto=[]
    for side,arm in (('stock',a),('candidate',b)):
        if not arm['uncapped_requested']:
            veto.append(side+' cap or VSync')
        if not arm['elapsed_match']:
            veto.append(side+' elapsed gates')
        if arm['readiness_overlaps_walk']:
            veto.append(side+' late completion')
    proof=None
    if clocked:
        import PaceEdges
        proof=PaceEdges.compare(a['travel_proof'],b['travel_proof'])
        veto.extend(proof['withheld'])
    delta={}
    if not veto:
        for name,left in a['phases'].items():
            right=b['phases'][name]
            delta[name]={k:{q:round(y[q]-x[q],5) for q in ('median','p95','p99','maximum')}
                         for k,x,y in [('FrameTime',left['frames'],right['frames'])]+[
                             (key,left['threads'][key],right['threads'][key]) for key in w.MAIN[1:]]}
    return dict(stock=a,candidate=b,pose_check=proof,withheld=veto,candidate_minus_stock_ms=delta,
                limit='Only clocked mode checks five pawn poses. Actual primary, independent load and presentation not certified. '
                      'Missing or zero optional counters are unpriced. Draws, pass costs and memory are whole-scene.')


STATIONS=(1075,1091,1107,1133,1165,1196,1241,1289,1341,1389)


def footprint(stock,candidate,hidden):
    """Full raster paired sky changes only. Never count pixels over opaque terrain as sky."""
    require(stock.shape==candidate.shape==hidden.shape and stock.dtype==candidate.dtype==hidden.dtype==bool,
            'Different binary masks')
    require(not (hidden & ~(stock & candidate)).any(),'Background vanished with the stand')
    eligible=int((~hidden).sum())
    closed=int((~stock & candidate).sum())
    opened=int((stock & ~candidate).sum())
    retained=int((stock & candidate & ~hidden).sum())
    return dict(total_px=int(stock.size),background_sky_px=eligible,closed_px=closed,opened_px=opened,
                retained_blocked_px=retained,net_px=closed-opened,
                changed_of_background_sky=(closed+opened)/eligible if eligible else None)


def depth_join(paths,core,crossing=False):
    # Reuse Core's chunk, CRC, optical, weather, foreground and hidden-pose checks.
    import sys
    sys.path.insert(0,str(core/'Tools/Radiance'))
    try:
        import CanopyDepth as depth
    finally:
        sys.path.pop(0)
    on=[]
    reference=None
    stations=None if crossing else STATIONS
    for i,path in enumerate(paths):
        visible=i%2==0
        living=i>=2
        text=read(path)
        result=visit(text,need_groups=True)
        require(result['living']==living and 'WOODLAND_SEATS total=8922 missing=0' in text,
                'Missing accepted seats or wrong arm')
        if crossing:
            samples=depth.crossing(path,visible,living)
            if stations is None:
                stations=tuple(samples)
            require(len(samples)==5 and len({sample[0]['station'] for sample in samples.values()})==5,
                    'Need five distinct stops')
        else:
            samples=depth.read(path,visible,living)
        require(tuple(samples)==stations,'Need the full preselected crossing')
        require(result['readiness']['last_row']<min(stations)-1,'Unsettled station')
        for f,(controls,mask) in samples.items():
            require(controls['rows']=='8922' and (crossing or controls['station']==('Walk' if f<1219 else 'Gold'))
                    and controls['sight']==samples[stations[0]][0]['sight'],'Different station')
        if visible:
            world=result
            views=samples
        else:
            for k in ('quality','groups','other_displays','young_ids'):
                require(world[k]==result[k],'Visible/hidden drift in '+k)
            if reference is None:
                reference=samples
            else:
                require(all(samples[f][0]==reference[f][0] and
                            (samples[f][1]==reference[f][1]).all() for f in stations),
                        'Different background, pose, weather or projection')
            on.append((world,views,depth.paired(views,samples)))
    (a,sa,angular_a),(b,sb,angular_b)=on
    same_world(a,b)
    verified=check_groups(a['groups'],b['groups'])
    rows={}
    for f in stations:
        x,y=sa[f][1],sb[f][1]
        rows[f]=dict(station=sa[f][0]['station'],eye_cm=sa[f][0]['eye'],pixel_changes=footprint(x,y,reference[f][1]),
                     stock=angular_a[f],candidate=angular_b[f])
    return dict(verified=verified,quality=a['quality'],direction='forward' if sa[stations[0]][0]['sight']=='1' else 'up',
                forced_spruce_triangles=a['forced_spruce_triangles'],frames=rows,
                limit='Pixel changes cover the full primary. Core angular main is forward or the zenith cone. '
                      'Depth over other geometry is ambiguous. Neither quantity measures fragment overdraw or timing.')


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--core',type=Path,default=Path(__file__).resolve().parents[3])
    sub=parser.add_subparsers(dest='mode',required=True)
    sub.add_parser('arrival').add_argument('log',type=Path)
    sub.add_parser('visual').add_argument('logs',type=Path,nargs='+')
    for name in ('depth','cross-depth'):
        sub.add_parser(name).add_argument('planes',type=Path,nargs=4,metavar='LOG')
    for name in ('walk','clocked'):
        sub.add_parser(name).add_argument('pair',type=Path,nargs=4,metavar='FILE')
    args=parser.parse_args()
    if args.mode=='arrival':
        result=visit(read(args.log))
    elif args.mode in ('depth','cross-depth'):
        result=depth_join(args.planes,args.core,args.mode=='cross-depth')
    elif args.mode=='visual':
        result=visuals(args.logs,motion.readers(args.core))
    else:
        result=realtime(args.pair[:2],args.pair[2:],args.mode=='clocked')
    print(json.dumps(result,indent=2,allow_nan=False))


if __name__=='__main__':
    main()

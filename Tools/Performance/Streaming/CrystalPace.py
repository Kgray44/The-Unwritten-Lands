"""Closed Wildwood CSV + log only. Keep arrival, W/V travel and braking apart."""
import argparse
from datetime import datetime
import json
import math
from pathlib import Path
import re

import ForestLightPace as stationary
import WildwoodPace as w

require = w.require
QUERIES = stationary.QUERIES[:5]
CLEAN = set(('game unattended renderoffscreen nosplash nosound freegaze fieldcamera waymarktest bookroute '
             'covemenureview verdantroam livingwilds nolivecoding nop4 norestoreopenassets noautorecompile '
             'windowed forceres resx resy noini savetouserdir csvgpustats csvcategories exitaftercsvprofiling '
             'execcmds csvexeccmds').split())
SCOPES = ('GPU/RenderVelocities','GPU/ShadowDepths','GPU/ShadowProjection','GPU/TemporalSuperResolution',
          'GPU/Fog','GPU/VolumetricFog','GPU/Translucency','GPU/SubmitBufferUploads',
          'GPU/VolumetricCloudShadow','Exclusive/GameThread/EventWait','Exclusive/RenderThread/EventWait')
MEMORY = ('PhysicalUsedMB','GPUMem/LocalUsedMB','GPUMem/LocalBudgetMB','TransientMemoryUsedMB')
# Permit only disclosed fixed controls in addition to the query-only benchmark.
# A request is not proof of the effective renderer setting.
SETUP = ('r.dynamicres.operationmode 0','r.secondaryscreenpercentage.gameviewport 100',
         'r.depthoffieldquality 0','r.screenpercentage 100',
         'r.tsr.velocity.weightclampingsamplecount 2','r.volumetricfog.historyweight 0.70')
ENTRY = ('Exclusive/GameThread/UInstancedStaticMeshComponent_CreateAllInstanceBodies',
         'Exclusive/GameThread/UInstancedStaticMeshComponent_AddInstancesInternal',
         'Exclusive/GameThread/EventWait/EndPhysics','Exclusive/GameThread/DeferredTickTime',
         'Exclusive/GameThread/EndOfFrameUpdates')
COMMAND = r'CsvExecCommand : ([^"\r\n]+)" \[Frame (\d+)\]'
FIELDS = {'island':'GENESIS_ISLAND digest=845b1ddb ', 'forest':'WILDWOOD_FOREST digest=845b1ddb ',
          'arrival':'VERDANT_ARRIVAL placed=1 fallback=0 ', 'floor':'WILDWOOD_FLOOR ',
          'litter':'WILDWOOD_LITTER bound=1 '}


def clock(text, pos):
    line = text[text.rfind('\n',0,pos)+1:pos]
    match = re.match(r'\[([^]]+)\]\[\s*(\d+)\]',line)
    require(match, 'Missing wall clock or prefix')
    stamp, prefix = match.groups()
    return datetime.strptime(stamp,'%Y.%m.%d-%H.%M.%S:%f'), int(prefix)


def readiness(text, total, anchors_extra=()):
    # Resolve wrapped log prefixes against observed CSV events, never a guessed epoch.
    events = list(re.finditer(COMMAND, text))
    anchors = sorted([(m.start(),int(m[2])) for m in events]+list(anchors_extra))
    end = re.search(r'Capture Stop requested|Capture Ending', text)
    require(end and anchors and anchors[-1][0]<end.start(), 'Missing capture boundary')
    anchors.append((end.start(),total))
    offsets = {(clock(text,p)[1]-f)%1000 for p,f in anchors}
    require(len(offsets)==1, 'Inconsistent event indices')
    offset = offsets.pop()
    ready = {}
    for key, tag in FIELDS.items():
        pos = text.find(tag)
        require(text.count(tag)==1 and anchors[0][0]<pos<anchors[-1][0], 'Missing or repeated '+key)
        lo = max(f for p,f in anchors if p<pos)
        hi = min(f for p,f in anchors if p>pos)
        n = lo+(clock(text,pos)[1]-offset-lo)%1000
        require(n<=hi<n+1000, 'Ambiguous '+key)
        ready[key] = n
    require(max(ready['island'],ready['forest'])<=ready['arrival']<=min(ready['floor'],ready['litter']),
            'Unexpected arrival order')
    return ready


def series(header, rows, field, first):
    values = [(first+i,x) for i,x in enumerate(w.values(header, rows, field)) if x is not None]
    if not values:
        return None
    peak, _ = max(values,key=lambda p:p[1])
    samples = [x for _,x in values]
    return dict(**w.FrameAudit.summary(samples), mean=math.fsum(samples)/len(samples), peak_row=peak,
                missing=len(rows)-len(samples), first=values[0], last=values[-1])


def phase(header, rows, lo, hi):
    require(1<=lo<=hi<=len(rows), 'Truncated phase')
    data = rows[lo-1:hi]
    base = w.phase(header,data)
    dt = w.values(header,data,'FrameTime')
    gpu = w.values(header,data,'GPUTime')
    return dict(**base, rows=[lo,hi], worst_row=lo+dt.index(max(dt)),
                misses={hz:dict(engine=sum(t>1000/hz for t in dt),gpu=sum(t>1000/hz for t in gpu))
                        for hz in (60,90,120)},
                counters={k:series(header,data,k,lo) for k in SCOPES+MEMORY})


def transition(header, rows, ready):
    start = min(ready.values())
    end = max(ready.values())
    require(start>1 and end<=len(rows), 'No entry boundary')
    dt = w.values(header,rows[start-1:end],'FrameTime')
    require(all(dt), 'Missing arrival interval')
    return dict(events=ready, through_last_marker_ms=math.fsum(dt), worst_ms=max(dt),
                worst_row=start+dt.index(max(dt)),
                counters={k:series(header,rows[start-2:end],k,start-1) for k in MEMORY+SCOPES+ENTRY},
                limit='Aggregate samples from one row before realization. No allocation ownership or render fence.')


def crossing(dt, start, target_ms):
    # One-based rows. Include the whole interval crossing the elapsed target.
    elapsed = 0.
    for n in range(start,len(dt)+1):
        value = dt[n-1]
        require(value and value>0 and math.isfinite(value), 'Missing elapsed sample')
        elapsed += value
        if elapsed >= target_ms-1e-7:
            return n
    raise ValueError('Truncated real-time hold')


def travel(header, rows, edges, stamps):
    down, toggle, up, release = edges
    require(0<down<toggle<up<release<len(rows) and up==toggle+1,'Invalid W/V order')
    dt = w.values(header,rows,'FrameTime')
    require(all(dt[down-1:release]), 'Missing timing across movement')
    gates = {}
    for key, edge, target in [('perspective',toggle,128000/60),('release',release,668000/60)]:
        measured = (stamps[edge]-stamps[down]).total_seconds()*1000
        interval = math.fsum(dt[down-1:edge-1])
        # Log stamps delimit actual commands. CSV frame boundary may be phase-shifted.
        uncertainty = min(1000/60,max(dt[edge-2],dt[edge-1],dt[down-1]))+1
        require(measured>0, 'Clock reversal')
        gates[key] = dict(target_ms=target, wall_ms=measured, csv_ms=interval, error_ms=measured-target,
                          edge_tolerance_ms=uncertainty,
                          within_edge=abs(measured-target)<=uncertainty and abs(interval-target)<=uncertainty)
    end = crossing(dt,release,191000/60)
    windows = dict(rear=(down,toggle-1), first_person_request=(toggle,release-1),
                   held=(down,release-1), brake_and_hold=(release,end), route=(down,end))
    return dict(gates=gates, elapsed_match=all(v['within_edge'] for v in gates.values()),
                phases={key:phase(header,rows,*span) for key,span in windows.items()})


def visit(log, path, *, living=False, observe=None, clocked=False):
    require(log.stat().st_size<=12<<20,'Bounded timing log required')
    text=log.read_text(encoding='utf-8',errors='replace')
    require(text.count('LogExit: Exiting.')==1 and not re.search(
        r'Fatal error|Ensure condition|: Error:|REGION_REJECT|MOTION_(?:HOST|REQUEST)|RAD_(?:START|VIEW|FIELD|STOP|SITE|CRYSTAL)'
        r'|O11_CANOPY |RAD_CANOPY|Tracing Screenshot|Screenshot saved|FindFloor: BP_|GENESIS_FACE selected=|GENESIS_LIGHT evening=1|GENESIS_WIND rising=',text,re.I),
        'Diagnostic or incomplete visit')
    forest=w.single(r'WILDWOOD_FOREST digest=845b1ddb (trees=8922 bodies=8594 outside=8598 groups=\d+ ids=2f28620e5b94821d)',text)
    canopy=w.single(r'WILDWOOD_CANOPY parents=8922 snapshot=(7a44f0a524e30890)',text)
    floor=w.single(r'WILDWOOD_FLOOR (roots=\d+ outside=\d+ trunks=\d+ lupines=\d+ faces=\d+ patches=\d+)',text)
    require('UPLANDS digest=845b1ddb ' in text, 'Unexpected world')
    events=list(re.finditer(COMMAND,text))
    commands=[(int(m[2]),m[1]) for m in events]
    require(len({n for n,k in commands})==len(commands),'Multiple commands at an edge')
    if clocked:
        import PaceEdges
        pulse=PaceEdges.records(text,commands,clock,QUERIES)
        edges=pulse['edges'][:4]
    else:
        keys=[(n,k) for n,k in commands if k.lower() not in QUERIES]
        require(keys[:12]==w.EDGES[:12] and [k for _,k in keys[12:]]==
                ['Input.+key W','Input.+key V','Input.-key V','Input.-key W'], 'Wrong walk')
        edges=[n for n,k in keys[12:]]
    settings={}
    for k in QUERIES:
        matches=set(re.findall(r'\]\s*'+re.escape(k)+r'\s*=\s*"([^"]+)"\s+LastSetBy:\s*(\w+)',text,re.I))
        require(len(matches)==1,'Missing or inconsistent '+k)
        value,source=matches.pop()
        require(math.isfinite(float(value)),'Invalid setting')
        settings[k]=(float(value),source)
    ident=w.single(r'Metadata set : csvid="([A-Fa-f0-9]{32})"',text).upper()
    flags=[]
    def command(cmd):
        n=int(w.single(r'(?i)csvprofile frames=(\d+)',cmd))
        args,_=w.switches(cmd,False,edges=commands,frames=n,queries=QUERIES+SETUP)
        settings_requested=[s.strip().lower() for s in args['execcmds'].split(',') if s.strip().lower() in SETUP]
        require(len(set(settings_requested))==len(settings_requested), 'Duplicate startup settings')
        if clocked:
            require(args.pop('o11pacewalk',None)=='','Missing walk gate')
        if living:
            require(args.pop('livingcanopy',None)=='','Missing or valued LivingCanopy flag')
        require(set(args)==CLEAN and all(not args[k] for k in CLEAN-{'resx','resy','csvcategories','execcmds','csvexeccmds'}),
                'Unexpected timing flags')
        args['setup']=settings_requested
        flags.append((n,args))
    header,rows,_=w.Capture.read_csv(path,expected_id=ident,check_command=command)
    actual=[(n,c) for n,row in enumerate(rows,1) for c in re.findall(r'CsvExecCommand : ([^#;]+)',row[0])]
    require(len(flags)==1 and flags[0][0]==len(rows) and actual==commands,'Truncated or unmatched controls')
    cfg,span=w.metadata(path)
    output=[int(cfg['systemresolution.res'+a]) for a in 'xy']
    require(output==[int(flags[0][1]['res'+a]) for a in 'xy'] and
            float(cfg['vsyncenabled'])==settings['r.vsync'][0], 'Output or VSync disagrees')
    stamps=pulse['stamps'] if clocked else {int(m[2]):clock(text,m.start())[0] for m in events}
    ready=readiness(text,len(rows),pulse['anchors'] if clocked else ())
    require(edges[0]>ready['arrival'], 'Walk preceded arrival')
    groups = re.findall(r'Applying CVar settings from Section \[(\w+Quality@\w+)\]',text)
    require(any(g.startswith('ShadowQuality@') for g in groups), 'Unknown graphics quality')
    result=dict(ident=ident,span=span,quality=groups,forest=forest,canopy=canopy,floor=floor,output=output,settings=settings,
                requested=flags[0][1]['setup'], device={k:cfg[k] for k in w.CONTEXT},
                primary='unverified',presented='NOT RUN',pose='unverified',edges=edges,
                uncapped_requested=settings['t.maxfps'][0]==settings['r.vsync'][0]==0,
                readiness_overlaps_walk=max(ready.values())>=edges[0],
                arrival=transition(header,rows,ready), **travel(header,rows,edges,stamps))
    if clocked:
        result['travel_proof']=PaceEdges.verify(pulse,rows,w.values(header,rows,'FrameTime'))
        result['pose']='five measured pawn poses, control rotation and perspective'
    if observe is not None:
        result['observation']=observe(text,header,rows,result)
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('log',type=Path)
    p.add_argument('csv',type=Path)
    a=p.parse_args()
    print(json.dumps(visit(a.log,a.csv),indent=2,allow_nan=False))

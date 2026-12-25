"""Strict supplemental readback for private shrub A population coverage.
Ordinary ArtEvidence and hydraulic/full8 evidence remain required independently."""
import math,re
SCENES=('Forest','Bank','Raised','Slope','Offtrail','ForestReturn','Shore','PondOutlet')
def req(x,m):
    if not x:raise ValueError(m)
def fields(line,marker):
    return dict(re.findall(r'(\w+)=([^\s]+)',line.split(marker+' ',1)[1]))
def xy(s):return tuple(map(float,s.split(',')))
def inspect(raw,native_sha,optical_sha):
    live={};pending={};habitats={};history={};seen_ids={};regions={};admitted=0;resident=None;peak=0;retired=0;reentry=0
    req('STUDIO_SHRUB_POPULATION_FAIL' not in raw,'native shrub owner failure')
    for line in raw.splitlines():
        if 'STUDIO_SHRUB_POPULATION_ADMITTED ' in line:
            v=fields(line,'STUDIO_SHRUB_POPULATION_ADMITTED');admitted+=1
            req(v['mask']=='1' and v['variant']=='0' and v['actual_graph']=='1' and v['default']=='0' and v['release']=='0' and v['native_sha256']==native_sha and v['optical_sha256']==optical_sha,'exact individually reviewed A-only admission')
        elif 'STUDIO_SHRUB_POPULATION_HABITAT ' in line:
            v=fields(line,'STUDIO_SHRUB_POPULATION_HABITAT');t=v['tile'];id=v['id']
            req(t not in live and id not in habitats.setdefault(t,{}) and v['valid']=='1' and v['wet']=='0' and v['channel']=='0' and 0<=float(v['depth_m'])<=.001 and 0<=float(v['slope'])<=.42 and .30<=float(v['moisture'])<=.95 and .22<=float(v['exposure'])<=.89 and .18<=float(v['canopy'])<=.80 and 0<=float(v['rock'])<=.42 and float(v['drainage'])>=1.8 and float(v['arrival_distance'])>=36.,'actual eligible rooted habitat')
            habitats[t][id]=v
        elif 'STUDIO_SHRUB_POPULATION_INSTANCE ' in line:
            v=fields(line,'STUDIO_SHRUB_POPULATION_INSTANCE');t=v['tile'];id=v['id'];x,y=xy(v['root_m'])
            req(admitted==1 and t not in live and v['variant']=='0' and tuple(map(int,t.split(',')))==(math.floor(x/16),math.floor(y/16)) and v['source'].endswith('/SM_shrub_03_a.SM_shrub_03_a') and v['material'].endswith('/M_shrub_03_RootWind.M_shrub_03_RootWind'),'native exact signed tile and mesh')
            req(all(v[k]==z for k,z in {'basal_support':'6','ring_support':'8','query_equal':'1','collision':'0','nav':'0','wpo':'1','scale':'1','yaw':'0'}.items()) and float(v['root_error_cm'])<=.01,'native actual seated visual-only root')
            cpd=xy(v['cpd']);req(len(cpd)==4 and all(abs(a-b)<1e-4 for a,b in zip(cpd,(-.18257150,40.27838144,-.16823190,-.00429280))),'exact native rooted material ABI')
            req(id in habitats.get(t,{}) and habitats[t][id]['root_m']==v['root_m'],'actual matched physical habitat / instance')
            req(id not in pending.setdefault(t,{}) and (id not in seen_ids or seen_ids[id]==(t,v)),'nonduplicated stable visual identifier and root pose')
            pending[t][id]=v;seen_ids[id]=(t,v)
        elif 'STUDIO_SHRUB_POPULATION_TILE ' in line:
            v=fields(line,'STUDIO_SHRUB_POPULATION_TILE');t=v['tile'];count=int(v['count']);items=pending.pop(t,{});hab=habitats.pop(t,{})
            req(admitted==1 and t not in live and count==len(items)==len(hab) and set(items)==set(hab) and 0<=count<=6 and int(v['canonical_near'])+count<=320 and v['budget']=='320' and v['actual_registered']=='1' and v['component_registered']==str(int(count>0)) and v['visual_only']=='1' and v['release']=='0' and (v['edge']=='0' or count==0),'actual registered per-tile budget/count')
            payload=dict(ids=v['ids'],items=items,habitat=hab,canonical_near=v['canonical_near'],edge=v['edge'])
            if t in history:req(history[t]==payload,'exact stable reentry IDs/pose and canonical count');reentry+=1
            history[t]=payload;live[t]=payload;peak=max(peak,len(live));req(peak<=9,'bounded 3x3 live ring')
        elif 'STUDIO_SHRUB_POPULATION_RETIRE ' in line:
            v=fields(line,'STUDIO_SHRUB_POPULATION_RETIRE');t=v['tile']
            req(t in live and live[t]['ids']==v['ids'] and len(live[t]['items'])==int(v['count']),'exact retired live tile/IDs');live.pop(t);retired+=1
        elif 'STUDIO_SHRUB_POPULATION_RESIDENT ' in line:
            resident=fields(line,'STUDIO_SHRUB_POPULATION_RESIDENT')
        elif 'STUDIO_COVERAGE_SEAT_RESIDENCY ' in line or 'STUDIO_HYDRAULIC_SEAT_RESIDENCY ' in line:
            marker='STUDIO_COVERAGE_SEAT_RESIDENCY' if 'STUDIO_COVERAGE_SEAT_RESIDENCY ' in line else 'STUDIO_HYDRAULIC_SEAT_RESIDENCY'
            v=fields(line,marker);req(resident is not None and math.dist(xy(v['actual_seat_m']),xy(resident['xy_m']))<=.001,'actual resident ring focus readback');tx,ty=map(int,resident['focus'].split(','))
            expected={f'{ix},{iy}' for iy in range(ty-1,ty+2) for ix in range(tx-1,tx+2) if -16<=ix<16 and -16<=iy<16}
            req(expected.issubset(live) and int(resident['tiles'])==len(expected) and int(resident['instances'])==sum(len(live[t]['items']) for t in expected),'actual region shrub ring resident')
            regions[v['scene']]={'actual_tile_count':len(expected),'actual_shrubs':sum(len(live[t]['items']) for t in expected),'native_ids':sorted(id for t in expected for id in live[t]['items'])}
    req(admitted==1 and not pending and not habitats and tuple(regions)==SCENES and len(seen_ids)>0 and retired>0 and reentry>0,'full8 actual scope, nonempty population, retire and stable reentry evidence')
    return dict(actual_full8_regions=regions,unique_registered=len(seen_ids),unique_tiles=len(history),peak_live_tiles=peak,actual_retirements=retired,actual_reentries=reentry,variant_mask=1,actual_population_registered=True,optical_population_qualified=False,release_eligible=False)

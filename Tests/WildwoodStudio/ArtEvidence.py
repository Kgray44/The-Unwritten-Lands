"""Studio native art evidence, separate from visual/wind/performance approval."""
import math,re
from collections import Counter
BASE='/Game/Foundry/Scans/'
SKIN='/Game/Megaplant_Library/Tree_'
def source(role,variant):
    if role in (0,1,2,3):
        species='Norway_Spruce' if role in (0,2) else 'European_Aspen'
        name=f'Tree_{species}_01';letter='D' if role in (2,3) else 'ABC'[variant]
        return f'{SKIN}{species}/{name}/{name}_{letter}'
    if role==4:return BASE+'Fern/fern_02_2k/StaticMeshes/fern_02_'+'abcd'[variant]
    if role==5:
        names=['large_a','large_b','large_c','mid_a','mid_b','mid_c','small_a','small_b','tall_a','tall_b','tall_c','tiny_a','tiny_b','tiny_c','tiny_d','tiny_e','tiny_f']
        return BASE+'Grass/grass_medium_01_2k/StaticMeshes/grass_medium_01_'+names[variant]+'_LOD0'
    if role==6:return BASE+'Flower/dandelion_01_2k/StaticMeshes/dandelion_01_'+'abcde'[variant]+'_LOD0'
    if role==7:return BASE+f'Moss/rock_moss_set_01_2k/StaticMeshes/rock_moss_set_01_rock0{variant+1}'
    if role==8:return BASE+'Stone/SM_xlnkecr_tier_2/StaticMeshes/SM_xlnkecr_tier_2'
    if role==9:return BASE+'Roots/pine_roots_2k/StaticMeshes/pine_roots_'+'ab'[variant]
    if role==10:return BASE+'Log/dead_tree_trunk_2k/StaticMeshes/dead_tree_trunk_2k'
    if role==11:return BASE+'Stump/tree_stump_01_2k/StaticMeshes/tree_stump_01_2k'
    if role==12:return BASE+'Cliff/xibjbg3_tier_1/StaticMeshes/xibjbg3_tier_1'
    if role==13:return '/Game/BlackAlder/Geometry/SimpleWind/SM_BlackAlder_'+('Sapling_01','Sapling_05','Seedling_01')[variant]
    if role in (14,15,16,17,18,19):
        asset={14:'shrub_02',15:'shrub_04',16:'nettle_plant',17:'moss_01',18:'dead_tree_trunk_02',19:'root_cluster_01'}[role]
        names={14:['a','b','c','d'],15:['a','b','c','d'],16:['medium_a','medium_b','small_a','small_b','tall_a','tall_b'],17:['a','b','c','d','e','f','g','h','i','j','tall_a','tall_b']}
        prefix=f'/Game/Foundry/StudioCC0/{asset}/StaticMeshes/'
        if role==18:return prefix+asset+'_2k_'+asset+'_LOD0'
        if role==19:return prefix+asset+'_2k'
        return prefix+asset+'_2k_'+asset+'_'+names[role][variant]+'_LOD0'
    raise ValueError('Unknown role')
LIMITS=(3,3,1,1,4,17,5,6,1,2,1,1,1,3,4,4,6,12,1,1)
NAMES=('Spruce','Aspen','SpruceYoung','AspenYoung','Fern','Grass','Flower','Moss','Stone','Root','Deadwood','Stump','Cliff','AlderYoung','ShrubMiddle','ShrubFringe','Nettle','LivingMoss','ScanDeadfall','ScanRoot')
CROWN=r'STUDIO_CROWN_SOURCE role=(\d+) variant=(\d+) source=(\S+) width_m=([.\d]+) depth_m=([.\d]+) height_m=([.\d]+) mean_footprint_m=([.\d]+)'
ALDER_SOURCE=r'STUDIO_ALDER_SOURCE role=13 variant=(\d+) source=(\S+) width_m=([.\d]+) depth_m=([.\d]+) height_m=([.\d]+)'
ALDER_BATCH=r'STUDIO_ALDER_BATCH variant=(\d+) source=(\S+) material=(\S+) wpo=(\d+) actual_native_scale=(\d+) count=(\d+)'
ALDER_MATERIAL='/Game/BlackAlder/RuntimeWind/MI_BlackAlder_Sapling_TwoSided'
BATCH=r'STUDIO_ART_BATCH tile=(-?\d+),(-?\d+) role=(\d+) variant=(\d+) source=(\S+) count=(\d+) interaction=(\d+)'
TILE=r'STUDIO_ART_TILE tile=(-?\d+),(-?\d+) instances=(\d+) assemblies=(\d+) tree_collision=(\d+) physical_scans=(\d+) fallback_scan_collision=(\d+) rooted=(\d+) pose=([0-9a-fA-F]+) ids=([0-9a-fA-F]+) max_seat_delta_cm=([.\d]+)'
ROUTE=r'STUDIO_ART tile=(-?\d+),(-?\d+) canopy=(\d+) placements=(\d+) assemblies=(\d+)'
def inspect_art(text, tile_budget=232, production=False,spatial_layers=False):
    if 'STUDIO_ART failed' in text:raise ValueError('Native Studio admission failed')
    crowns={};visits=0;repeat=0;prior={};rows={};pending=None;roles=Counter();variants={i:set() for i in range(len(NAMES))}
    total=Counter();peak=0;alder_sources={};alder_pending=None;midstory_pending=None
    for line in text.splitlines():
        m=re.search(CROWN,line);b=re.search(BATCH,line);t=re.search(TILE,line);route=re.search(ROUTE,line)
        a=re.search(ALDER_SOURCE,line);ab=re.search(ALDER_BATCH,line)
        if a:
            v=int(a.group(1));path=a.group(2);dimensions=tuple(map(float,a.groups()[2:]))
            if not 0<=v<3 or path!=source(13,v)+'.'+source(13,v).rsplit('/',1)[-1] or min(dimensions)<=0:raise ValueError('Invalid measured Alder source')
            if v in alder_sources and alder_sources[v]!=dimensions:raise ValueError('Alder source bounds changed')
            alder_sources[v]=dimensions
        if ab:
            v=int(ab.group(1));path,material=ab.group(2,3);wpo,native,count=map(int,ab.groups()[3:])
            if alder_pending is not None or not 0<=v<3 or path!=source(13,v) or material!=ALDER_MATERIAL or wpo!=1 or native!=1 or not 0<count<=tile_budget:raise ValueError('Alder material/instance receipt mismatch')
            alder_pending=(v,count)
        if m:
            role,variant=map(int,m.groups()[:2]);path=m.group(3);width,depth,height,mean=map(float,m.groups()[3:]);k=(role,variant)
            if role not in (0,1) or not 0<=variant<3 or path!=source(role,variant)+'.'+source(role,variant).rsplit('/',1)[-1] or min(width,depth,height,mean)<=0 or abs(math.sqrt(width*depth)-mean)>.003:raise ValueError('Invalid native crown dimensions/source')
            value=(path,width,depth,height,mean)
            if k in crowns and crowns[k]!=value:raise ValueError('Crown measurement changed')
            crowns[k]=value
        if b:
            x,y,role,variant=map(int,b.groups()[:4]);path=b.group(5);count,contact=map(int,b.groups()[5:]);k=(x,y);slot=(role,variant,contact)
            if pending is not None or not 0<=role<(len(LIMITS) if production else 14) or not 0<=variant<LIMITS[role] or path!=source(role,variant) or not 0<count<=tile_budget or contact not in range(4):raise ValueError('Invalid actual art source or pending tile')
            if rows and k!=next(iter(rows)):raise ValueError('Interleaved tile batch')
            if (role<=3 and contact!=2) or (role in (4,5,6) and contact!=1) or (role in (7,9) and contact!=0) or (role in (8,10,11,12) and contact not in (0,3)) or (role==13 and contact!=(2 if variant<2 else 0)) or (role in (14,15,16,17) and contact!=1) or (role in (18,19) and contact!=3):raise ValueError('Wrong exact role contact')
            if role==13:
                if alder_pending!=(variant,count):raise ValueError('Actual Alder WPO binding missing')
                alder_pending=None
            elif alder_pending is not None:raise ValueError('Unexpected pending Alder material binding')
            slots=rows.setdefault(k,{})
            if slot in slots:raise ValueError('Duplicate group')
            slots[slot]=count
        if t:
            x,y,count,assemblies,tree,solid,fallback,rooted=map(int,t.groups()[:8]);pose,ids=t.groups()[8:10];seat=float(t.group(11));k=(x,y);slots=rows.pop(k,{})
            if pending is not None or rows or count>tile_budget or count!=sum(slots.values()) or tree!=sum(n for (r,v,c),n in slots.items() if c==2) or solid+fallback!=sum(n for (r,v,c),n in slots.items() if c==3) or rooted!=sum(n for (r,v,c),n in slots.items() if c==1) or not 0<=seat<=60:raise ValueError('Native tile accounting/seat or collision mismatch')
            pending=(k,count,assemblies,tree,solid,fallback,rooted,pose,ids,seat,slots)
        mid=re.search(r"STUDIO_SPATIAL_MIDSTORY tile=(-?\d+),(-?\d+) mature=(\d+) sapling=(\d+) shrub=(\d+)",line)
        if mid:
            if not spatial_layers or midstory_pending is not None:raise ValueError("Unexpected/duplicate actual midstory receipt")
            midstory_pending=tuple(map(int,mid.groups()))
        if route:
            x,y,canopy,count,assemblies=map(int,route.groups())
            if pending is None or (x,y)!=pending[0] or (count,assemblies)!=pending[1:3] or canopy not in (0,1):raise ValueError('Missing actual native tile readback')
            slots=pending[-1]
            if spatial_layers and canopy:
                mature=sum(n for (r,v,c),n in slots.items() if r in (0,1))
                sapling=sum(n for (r,v,c),n in slots.items() if r in (2,3,13))
                shrub=sum(n for (r,v,c),n in slots.items() if r==14)
                if mature+sapling+shrub!=count or midstory_pending!=(x,y,mature,sapling,shrub):raise ValueError("Actual far midstory role/count mismatch")
                midstory_pending=None
            elif midstory_pending is not None or any((r in (0,1))!=bool(canopy) for r,v,c in slots):raise ValueError('Canopy/ground overlap')
            k=(x,y,canopy);visits+=1
            if k in prior:
                if prior[k]!=pending:raise ValueError('Native tile reentry changed actual art identity')
                repeat+=1
            else:
                prior[k]=pending;peak=max(peak,count)
                for (r,v,c),n in slots.items():roles[NAMES[r]]+=n;variants[r].add(v)
                total.update(tree_collision=pending[3],physical_scans=pending[4],fallback_scan_collision=pending[5],rooted=pending[6])
            pending=None
    if rows or pending is not None or alder_pending is not None or midstory_pending is not None or (roles.get('AlderYoung',0)>0 and set(alder_sources)!={0,1,2}) or len(crowns)!=6 or not prior:raise ValueError('Incomplete native art/crown evidence')
    return {'status':'MEASURED_NATIVE_ART_ONLY','unique_layer_tiles':len(prior),'visits':visits,'repeat_visits':repeat,'peak_unique_tile_instances':peak,'unique_roles':dict(roles),'unique_variants':{NAMES[r]:sorted(v) for r,v in variants.items() if v},'crown_measurements':[crowns[k] for k in sorted(crowns)],'native_contact_counts':dict(total),'visual_review_required':True,'wind_review_required':True,'performance_review_required':True,'release_eligible':False}

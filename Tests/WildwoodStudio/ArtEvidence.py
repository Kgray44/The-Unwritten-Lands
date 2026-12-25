"""Studio native art evidence, separate from visual/wind/performance approval."""
import math,re,hashlib,json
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
GROUND_NAMES=("GroundBranch","GroundTuft","GroundCelandine")
GROUND_ROLES=(("dry_branches_medium_01",("a","b","c")),("grass_medium_02",("a","b","c","d","e")),("celandine_01",("a_LOD0","b_LOD0","c_LOD0","d_LOD0","e_LOD0")))
GROUND_ADMISSION=r"STUDIO_GROUND_ART_TRIAL admitted=13 fresh_receipt_sha256=([a-f0-9]{64}) actual_visual_pending=1"
GROUND_SOURCE=r"STUDIO_GROUND_ACCENT_SOURCE role=(\d+) variant=(\d+) mesh=(\S+) material=(\S+) triangles=(\d+) opaque=1 rooted=([01])"
GROUND_BATCH=r"STUDIO_GROUND_ACCENT_ROOTED_BATCH role=(\d+) variant=(\d+) count=(\d+) heel_z=([+-]?[.\d]+) height=([.\d]+) heel_x=([+-]?[.\d]+) heel_y=([+-]?[.\d]+) wpo=1"
GROUND_TILE=r"STUDIO_GROUND_ACCENT_TILE tile=(-?\d+),(-?\d+) branch=(\d+) tuft=(\d+) broadleaf=(\d+) admitted=(\d+) rejected=(\d+) pending_visual=1(?: added=(\d+) replacements=(\d+))?"
GROUND_REPLACEMENT=r"STUDIO_GROUND_ACCENT_REPLACEMENT tile=(-?\d+),(-?\d+) id=([a-f0-9]{16}) old_role=(5|6) old_variant=(\d+) new_role=(21|22) new_variant=(\d+) xy_m=([+-]?[.\d]+),([+-]?[.\d]+) old_scale=([.\d]+) new_scale=([.\d]+) same_root=1 native=1"
class GroundProof:
    """Track approved new roles within the existing real native tile accounting.
    No path wildcard, no role bypass, no assertion of rendered WPO/motion."""
    def __init__(self,receipt):
        self.expected={}; self.seen=set(); self.admissions=0
        self.pending=None; self.summary=None; self.prior={};self.events=0;self.replacements={};self.replacement_history={}
        self.sha=None
        if receipt is None:return
        try:
            data=receipt.read_bytes(); self.sha=hashlib.sha256(data).hexdigest(); q=json.loads(data)
            if q["status"]!="APPROVED_PRIVATE_GROUND_ART_NATIVE_TRIAL_PENDING_RENDER" or q["manifest_sha256"]!="d745f347f400ec740e8715f01b43c92dc65df5c20a08bba094f1539eb3e8a620" or q["runtime_release_authority"] is not False or len(q["records"])!=13:raise ValueError("Wrong private ground-art receipt status")
            records=iter(q["records"])
            for i,(asset,variants) in enumerate(GROUND_ROLES):
                for v,variant in enumerate(variants):
                    path,material,w,d,h,root,tris,slots=next(records)
                    package=f"/Game/Foundry/StudioGroundArtCC0/{asset}/StaticMeshes/{asset}_2k_{asset}_{variant}"
                    mat=f"/Game/Foundry/StudioGroundArtCC0/{asset}/Materials/M_{asset}.M_{asset}"
                    if path!=package or material!=mat or not all(math.isfinite(x) for x in (w,d,h,root)) or min(w,d,h)<=0 or not isinstance(tris,int) or tris<=0 or not isinstance(slots,int) or slots<=0:raise ValueError("Wrong exact ground asset role/path/material")
                    self.expected[(20+i,v)]=(path,material,tris,int(i!=0))
            if len({x[0] for x in self.expected.values()})!=13:raise ValueError("Duplicate exact ground source")
        except (KeyError,TypeError,AttributeError,StopIteration,OSError,json.JSONDecodeError) as exc:raise ValueError("Invalid exact private ground-art receipt") from exc
    def line(self,line):
        if "STUDIO_GROUND_ART_TRIAL" not in line and "STUDIO_GROUND_ACCENT_" not in line:return
        if "STUDIO_GROUND_ACCENT_POSITION " in line or "STUDIO_GROUND_ACCENT_CONTACT " in line:
            if not self.sha:raise ValueError("Unexpected private ground-art position witness")
            return # exact per-position parser independently required by its explicit diagnostic route
        if not self.sha:raise ValueError("Private ground-art proof unexpectedly active")
        a=re.search(GROUND_ADMISSION,line);s=re.search(GROUND_SOURCE,line);b=re.search(GROUND_BATCH,line);t=re.search(GROUND_TILE,line);replacement=re.search(GROUND_REPLACEMENT,line)
        if sum(bool(x) for x in (a,s,b,t,replacement))!=1:raise ValueError("Malformed actual ground-art receipt")
        if a:
            if a[1]!=self.sha or (self.admissions and self.seen!=set(self.expected)) or self.pending is not None or self.summary is not None:raise ValueError("Ground-art admission hash or previous source scope")
            self.seen=set();self.admissions+=1
        if s:
            k=(int(s[1]),int(s[2]));actual=(s[3],s[4],int(s[5]),int(s[6]))
            if not self.admissions or k in self.seen or self.expected.get(k)!=actual:raise ValueError("Wrong/duplicate actual ground-art source material")
            self.seen.add(k)
        if b:
            r,v,n=map(int,b.groups()[:3]);coords=tuple(map(float,b.groups()[3:]))
            if self.pending is not None or self.seen!=set(self.expected) or (r,v) not in self.expected or r not in (21,22) or not 0<n<=36 or not all(math.isfinite(x) for x in coords) or coords[1]<=0:raise ValueError("Wrong actual rooted ground-art batch")
            self.pending=(r,v,n)
        if replacement:
            tx,ty=int(replacement[1]),int(replacement[2]);identity=replacement[3];old,oldv,new,newv=map(int,replacement.groups()[3:7]);x,y,oldscale,newscale=map(float,replacement.groups()[7:])
            if identity in self.replacements or not self.sha or self.seen!=set(self.expected) or (new,newv) not in self.expected or new!=(21 if old==5 else 22) or not 0<=oldv<LIMITS[old] or not .82-1.e-6<=newscale<=1.18+1.e-6 or oldscale<=0 or (math.floor(x/16),math.floor(y/16))!=(tx,ty):
                raise ValueError("Invalid actual compatible ground-art substitution provenance")
            row=(tx,ty,old,oldv,new,newv,x,y,oldscale,newscale)
            if identity in self.replacement_history and self.replacement_history[identity]!=row:raise ValueError("Actual replaced stable ID changed")
            self.replacements[identity]=row;self.replacement_history[identity]=row
        if t:
            if self.summary is not None or self.pending is not None:raise ValueError("Duplicate/interleaved ground-art tile")
            self.summary=tuple(map(int,t.groups()[:7]))+(tuple(map(int,t.groups()[7:])) if t[8] is not None else (int(t[6]),0))
    def batch(self,r,v,path,n,contact):
        if r<20:
            if self.pending is not None:raise ValueError("Unmatched rooted ground-art batch")
            return
        if self.seen!=set(self.expected) or (r,v) not in self.expected or path!=self.expected[(r,v)][0] or not 0<n<=36 or contact!=(0 if r==20 else 1):raise ValueError("Wrong private ground-art source/contact")
        if r==20:
            if self.pending is not None:raise ValueError("Static branch cannot claim rooted WPO")
        elif self.pending!=(r,v,n):raise ValueError("Missing exact rooted ground-art native WPO batch readback")
        self.pending=None
    def tile(self,x,y,canopy,slots):
        counts=tuple(sum(n for (r,v,c),n in slots.items() if r==role) for role in (20,21,22))
        if canopy:
            if self.summary is not None or any(counts) or self.replacements:raise ValueError("Ground-art leaked into far ownership")
        elif self.sha:
            if self.summary is None or self.summary[:5]!=(x,y,*counts) or self.summary[5]!=sum(counts) or self.summary[7]+self.summary[8]!=sum(counts) or self.summary[7]>12 or self.summary[8]>24 or self.summary[8]!=len(self.replacements):
                raise ValueError("Ground-art actual tile/role budget mismatch")
            byrole=Counter((q[4],q[5],1) for q in self.replacements.values())
            if any(q[:2]!=(x,y) for q in self.replacements.values()) or any(n>slots.get(k,0) for k,n in byrole.items()):
                raise ValueError("Substituted actual stable IDs outside their registered native batches")
            k=(x,y);state=(self.summary[2:],tuple(sorted(self.replacements)))
            if k in self.prior and self.prior[k]!=state:raise ValueError("Ground-art tile reentry changed actual summary")
            self.prior[k]=state;self.events+=1
        self.summary=None;self.replacements={}
    def finish(self):
        if self.pending is not None or self.summary is not None or self.replacements or (self.sha and (not self.admissions or self.seen!=set(self.expected) or not self.prior)):raise ValueError("Incomplete private ground-art native evidence")
        if not self.sha:return {}
        return {"actual_ground_art_tiles":{"unique_near_tiles":len(self.prior),"actual_tile_events":self.events,"actual_sources":len(self.expected),"native_admissions":self.admissions,"actual_unique_visual_substitutions":len(self.replacement_history),"receipt_sha256":self.sha,"rendered_motion_contact":"NOT_RUN","release_eligible":False}}
def inspect_art(text, tile_budget=232, production=False,spatial_layers=False,geology_layers=False,ground_art_receipt=None,grass_sward_tier=0,oak_receipt=None):
    if ground_art_receipt is not None and not production:raise ValueError('Private ground-art requires full admitted production palette')
    from OakCohortEvidence import OakProof,ROLE as OAK_ROLE
    oak=OakProof(oak_receipt);ground=GroundProof(ground_art_receipt);names=NAMES+GROUND_NAMES if (ground.sha or oak.sha) else NAMES
    if oak.sha:
        if not production or not spatial_layers or not geology_layers:raise ValueError("Oak private native production scope")
        names=names+("OakCohort",)
    if geology_layers and not spatial_layers:raise ValueError('Geology requires disjoint spatial layers')
    if 'STUDIO_ART failed' in text:raise ValueError('Native Studio admission failed')
    if grass_sward_tier not in (0,1,2):raise ValueError("Invalid exact grass sward trial tier")
    sward_groups=set()
    crowns={};visits=0;repeat=0;prior={};rows={};pending=None;roles=Counter();variants={i:set() for i in range(len(names))}
    total=Counter();peak=0;alder_sources={};alder_pending=None;midstory_pending=None
    geology_roles={};geology_summary=None;geology_admission=None;geology_prior={};geology_total=Counter()
    for line in text.splitlines():
        ground.line(line);oak.line(line)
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
            if pending is not None or not 0<count<=tile_budget or contact not in range(4):raise ValueError('Invalid actual art source or pending tile')
            if role<20 and (not 0<=role<(len(LIMITS) if production else 14) or not 0<=variant<LIMITS[role] or path!=source(role,variant)):raise ValueError('Invalid actual art source or pending tile')
            if role==OAK_ROLE:oak.batch(role,variant,path,count,contact)
            else:ground.batch(role,variant,path,count,contact)
            if rows and k!=next(iter(rows)):raise ValueError('Interleaved tile batch')
            if (role<=3 and contact!=2) or (role in (4,5,6) and contact!=1) or (role==9 and contact!=0) or (role==7 and contact not in ((0,3) if geology_layers else (0,))) or (role in (8,10,11,12) and contact not in (0,3)) or (role==13 and contact!=(2 if variant<2 else 0)) or (role in (14,15,16,17) and contact!=1) or (role in (18,19) and contact!=3):raise ValueError('Wrong exact role contact')
            if role==13:
                if alder_pending!=(variant,count):raise ValueError('Actual Alder WPO binding missing')
                alder_pending=None
            elif alder_pending is not None:raise ValueError('Unexpected pending Alder material binding')
            slots=rows.setdefault(k,{})
            sward=' sward=1' in line
            if sward:
                if not grass_sward_tier or role!=5 or variant not in (0,1,2) or contact!=1 or (k,slot) in sward_groups:raise ValueError('Unexpected/duplicate sward group')
                sward_groups.add((k,slot));slots[slot]=slots.get(slot,0)+count
            else:
                if slot in slots:raise ValueError('Duplicate ordinary group')
                slots[slot]=count
        if t:
            x,y,count,assemblies,tree,solid,fallback,rooted=map(int,t.groups()[:8]);pose,ids=t.groups()[8:10];seat=float(t.group(11));k=(x,y);slots=rows.pop(k,{})
            sward_groups={v for v in sward_groups if v[0]!=k}
            if pending is not None or rows or count>tile_budget or count!=sum(slots.values()) or tree!=sum(n for (r,v,c),n in slots.items() if c==2) or solid+fallback!=sum(n for (r,v,c),n in slots.items() if c==3) or rooted!=sum(n for (r,v,c),n in slots.items() if c==1) or not 0<=seat<=60:raise ValueError('Native tile accounting/seat or collision mismatch')
            pending=(k,count,assemblies,tree,solid,fallback,rooted,pose,ids,seat,slots)
        mid=re.search(r"STUDIO_SPATIAL_MIDSTORY tile=(-?\d+),(-?\d+) mature=(\d+) sapling=(\d+) shrub=(\d+)",line)
        if mid:
            if not spatial_layers or midstory_pending is not None:raise ValueError("Unexpected/duplicate actual midstory receipt")
            midstory_pending=tuple(map(int,mid.groups()))
        geo_role=re.search(r"STUDIO_GEOLOGY_ROLE tile=(-?\d+),(-?\d+) canopy=([01]) group=(bedrock|scree) role=(\d+) variant=(\d+) contact=(\d+) count=(\d+)",line)
        geo_summary=re.search(r"STUDIO_GEOLOGY_TILE tile=(-?\d+),(-?\d+) structural=(\d+) scree=(\d+) cliff=(\d+) moss_rock=(\d+) shoulders=(\d+) outcrops=(\d+) steep_outcrops=(\d+) burial_max_m=([.\d]+) scree_requested=(\d+) scree_budget_rejected=(\d+)",line)
        geo_admit=re.search(r"STUDIO_GEOLOGY_ADMISSION tile=(-?\d+),(-?\d+) sampled=(\d+) habitat=(\d+) roll_rejected=(\d+) fit_rejected=(\d+) clearance_rejected=(\d+)",line)
        if "STUDIO_GEOLOGY_" in line:
            if not geology_layers or sum(bool(x) for x in (geo_role,geo_summary,geo_admit))!=1:raise ValueError("Unexpected or malformed geology receipt")
            if geo_role:
                x,y,canopy=map(int,geo_role.groups()[:3]);group=geo_role[4];r,v,c,n=map(int,geo_role.groups()[4:])
                k=(x,y,canopy,group,r,v,c)
                if k in geology_roles or not 0<n<=tile_budget or not 0<=r<len(LIMITS) or not 0<=v<LIMITS[r]:raise ValueError("Invalid/duplicate geology role")
                if (group=="bedrock" and (canopy!=1 or r not in (7,8,12) or c!=3)) or (group=="scree" and (canopy!=0 or r not in (7,8) or c!=0)):raise ValueError("Geology layer/contact mismatch")
                geology_roles[k]=n
            if geo_summary:
                if geology_summary is not None:raise ValueError("Duplicate geology tile summary")
                geology_summary=(*map(int,geo_summary.groups()[:9]),float(geo_summary[10]),*map(int,geo_summary.groups()[10:]))
            if geo_admit:
                if geology_admission is not None:raise ValueError("Duplicate geology admission")
                geology_admission=tuple(map(int,geo_admit.groups()))
        if route:
            x,y,canopy,count,assemblies=map(int,route.groups())
            if pending is None or (x,y)!=pending[0] or (count,assemblies)!=pending[1:3] or canopy not in (0,1):raise ValueError('Missing actual native tile readback')
            slots=pending[-1]
            structural=scree=0
            if geology_layers:
                if any(k[:3]!=(x,y,canopy) for k in geology_roles):raise ValueError("Geology receipt wrong signed tile/layer")
                geology_slots={(r,v,c):n for (gx,gy,gc,g,r,v,c),n in geology_roles.items()}
                if any(n>slots.get(k,0) for k,n in geology_slots.items()):raise ValueError("Geology role exceeds actual registered native batch")
                structural=sum(n for k,n in geology_roles.items() if k[3]=="bedrock")
                scree=sum(n for k,n in geology_roles.items() if k[3]=="scree")
                if canopy:
                    if geology_admission is None or geology_admission[:2]!=(x,y):raise ValueError("Missing actual far geology admission")
                    _,_,sampled,habitat,roll,fit,clearance=geology_admission
                    if habitat>sampled or roll+fit+clearance>habitat:raise ValueError("Invalid geology admission hierarchy")
                    if geology_slots!={k:n for k,n in slots.items() if k[0] in (7,8,12)}:raise ValueError("Unexplained far native geology role")
                elif geology_admission is not None or any(r==7 and c==3 for r,v,c in slots):raise ValueError("Unexpected near structural geology")
                if geology_summary is None:
                    if geology_roles:raise ValueError("Unreported geology tile placements")
                else:
                    gx,gy,bed,scr,cliff,moss,shoulders,outcrops,steep,burial,requested,rejected=geology_summary
                    if (gx,gy)!=(x,y) or (bed,scr)!=(structural,scree) or cliff!=sum(n for (r,v,c),n in geology_slots.items() if r==12) or moss!=sum(n for (r,v,c),n in geology_slots.items() if r==7) or shoulders+outcrops+steep>bed or not math.isfinite(burial) or not 0<=burial<=10 or requested!=scr+rejected or (canopy and (requested or scr)) or (not canopy and bed) or not (bed or scr or requested):raise ValueError("Geology tile aggregate or budget mismatch")
                gkey=(x,y,canopy);gproof=(geology_admission,geology_summary,tuple(sorted(geology_slots.items())))
                if gkey in geology_prior:
                    if geology_prior[gkey]!=gproof:raise ValueError("Geology reentry changed native identity")
                else:
                    geology_prior[gkey]=gproof
                    geology_total.update(structural=structural,scree=scree,far_admissions=int(canopy))
                    if geology_admission:
                        geology_total.update(sampled=sampled,habitat=habitat,roll_rejected=roll,fit_rejected=fit,clearance_rejected=clearance)
                geology_roles={};geology_summary=None;geology_admission=None
            if spatial_layers and canopy:
                mature=sum(n for (r,v,c),n in slots.items() if r in (0,1,OAK_ROLE))
                sapling=sum(n for (r,v,c),n in slots.items() if r in (2,3,13))
                shrub=sum(n for (r,v,c),n in slots.items() if r==14)
                if mature+sapling+shrub+structural!=count or midstory_pending!=(x,y,mature,sapling,shrub):raise ValueError("Actual far midstory role/count mismatch")
                midstory_pending=None
            elif midstory_pending is not None or any((r in (0,1,OAK_ROLE))!=bool(canopy) for r,v,c in slots):raise ValueError('Canopy/ground overlap')
            ground.tile(x,y,canopy,slots);oak.tile(x,y,canopy,slots)
            k=(x,y,canopy);visits+=1
            if k in prior:
                if prior[k]!=pending:raise ValueError('Native tile reentry changed actual art identity')
                repeat+=1
            else:
                prior[k]=pending;peak=max(peak,count)
                for (r,v,c),n in slots.items():roles[names[r]]+=n;variants[r].add(v)
                total.update(tree_collision=pending[3],physical_scans=pending[4],fallback_scan_collision=pending[5],rooted=pending[6])
            pending=None
    if geology_roles or geology_summary is not None or geology_admission is not None or rows or pending is not None or alder_pending is not None or midstory_pending is not None or (roles.get('AlderYoung',0)>0 and set(alder_sources)!={0,1,2}) or len(crowns)!=6 or not prior:raise ValueError('Incomplete native art/crown evidence')
    ground_summary=ground.finish();ground_summary.update(oak.finish())
    if "STUDIO_GROUND_ACCENT_POSITION " in text:
        # This additional explicit witness is never discarded by generic
        # accounting. Its dedicated parser proves every actual new stable ID.
        from GroundArtPositionEvidence import inspect_positions
        ground_summary["actual_ground_art_positions"]=inspect_positions(text,json.loads(ground_art_receipt.read_bytes()))

    return {'status':'MEASURED_NATIVE_ART_ONLY','unique_layer_tiles':len(prior),'visits':visits,'repeat_visits':repeat,'peak_unique_tile_instances':peak,'unique_roles':dict(roles),'unique_variants':{names[r]:sorted(v) for r,v in variants.items() if v},'crown_measurements':[crowns[k] for k in sorted(crowns)],'native_contact_counts':dict(total),**ground_summary,**({'actual_geology':dict(geology_total)} if geology_layers else {}),'visual_review_required':True,'wind_review_required':True,'performance_review_required':True,'release_eligible':False}

"""Native coverage receipts: actual registered tile/asset/pose identity.
A successful capture does not establish a beautiful forest or final performance.
"""
from collections import defaultdict, Counter
import re

ROLES={0:("Grass","MI_LivingGrass"),1:("Fern","MI_LivingFern"),2:("Flower","MI_LivingFlower"),3:("Moss","rock_moss_set_01")}
TILES=r"LANTERN_COVER_TILE tile=(-?\d+),(-?\d+) canonical=(\d+) offers=(\d+) added=(\d+) budget=(\d+) root_or_lane=(\d+) rock_or_grass=(\d+) ground_rejected=(\d+)(?: attempts=(\d+) retry_added=(\d+) root_attempts=(\d+) rock_attempts=(\d+) ground_attempts=(\d+))?(?: core_offers=(\d+) dominant_core=(\d+) core_accepted=(\d+) fringe_accepted=(\d+))?"
BATCH=r"LANTERN_COVER_BATCH tile=(-?\d+),(-?\d+) role=(\d+)(?: variant=(\d+))? source=(\S+) material=(\S+) count=(\d+) pose=([0-9a-f]+) collision=(\d+) rooted=(\d+)"
RETIRE=r"LANTERN_COVER_RETIRE tile=(-?\d+),(-?\d+) batches=(\d+) remaining=(\d+)"

RELIEF_ROLES={0:("Fern",16),1:("Moss",12),2:("Stone",12),3:("Roots",3),4:("Log",2)}
RELIEF_BATCH=r"LANTERN_RELIEF_BATCH tile=(-?\d+),(-?\d+) role=(\d+) source=(\S+) material=(\S+) count=(\d+) pose=([0-9a-f]+) collision=(\d+) rooted=(\d+)"
RELIEF_TILE=r"LANTERN_RELIEF_TILE tile=(-?\d+),(-?\d+) offers=(\d+) added=(\d+) budget=(\d+)"
RELIEF_RETIRE=r"LANTERN_RELIEF_RETIRE tile=(-?\d+),(-?\d+) batches=(\d+) remaining=(\d+)"

def inspect_relief(text):
    if "LANTERN_RELIEF_GAP " in text:raise ValueError("Missing actual relief source/registration")
    pending=defaultdict(dict); prior={}; active=set(); roles=Counter(); peak=0; batches=0; retired=0; visits=0
    for line in text.splitlines():
        b=re.search(RELIEF_BATCH,line); t=re.search(RELIEF_TILE,line); r=re.search(RELIEF_RETIRE,line)
        if b:
            x,y,role,source,material,count,pose,collision,rooted=b.groups(); k=int(x),int(y); role=int(role); count=int(count)
            if role not in RELIEF_ROLES or k in active or role in pending[k]:raise ValueError("Duplicate/bad relief role")
            name,limit=RELIEF_ROLES[role]
            if not 0<count<=limit or collision!="0" or rooted!=("1" if role==0 else "0") or not source.startswith(f"/Game/Foundry/Scans/{name}/"):
                raise ValueError("Unapproved relief source, count, or physics")
            if role==0:
                if not (source.endswith("fern_02_b.fern_02_b") or source.endswith("fern_02_c.fern_02_c")) or material!="/Game/Foundry/RuntimeFoliage/LivingGround/MI_LivingFern.MI_LivingFern":raise ValueError("Wrong living fern")
            else:
                suffix=source.rsplit('/',1)[-1].split('.',1)[0]
                allowed={1:{f"rock_moss_set_01_rock0{i}":"rock_moss_set_01" for i in range(1,7)},2:{"SM_xlnkecr_tier_2":"MI_xlnkecr"},3:{"pine_roots_a":"pine_roots_a","pine_roots_b":"pine_roots_b"},4:{"dead_tree_trunk_2k":"dead_tree_trunk"}}[role]
                if suffix not in allowed or not source.endswith(f"/{suffix}.{suffix}") or not material.startswith(f"/Game/Foundry/Scans/{name}/") or not material.endswith(f"/{allowed[suffix]}.{allowed[suffix]}"):raise ValueError("Wrong original relief mesh/material")
            pending[k][role]=(source,material,count,pose)
        elif t:
            x,y,offers,added,budget=map(int,t.groups());k=x,y; byrole=pending.pop(k,{})
            if k in active or budget!=36 or not 0<=added<=min(offers,budget) or offers>144 or sum(v[2] for v in byrole.values())!=added:raise ValueError("Invalid relief tile accounting")
            identity=(offers,added,byrole);visits+=1
            if k in prior:
                if identity!=prior[k]:raise ValueError("Relief re-entry changed identities")
            else:
                prior[k]=identity
                for role,v in byrole.items():roles[RELIEF_ROLES[role][0]]+=v[2]
            if added:active.add(k)
            peak=max(peak,sum(prior[t][1] for t in active));batches=max(batches,sum(len(prior[t][2]) for t in active))
            if len(active)>225 or peak>8100 or batches>1125:raise ValueError("Relief residency cap exceeded")
        elif r:
            x,y,count,remaining=map(int,r.groups());k=x,y
            if k not in active or remaining or count!=len(prior[k][2]):raise ValueError("Relief retirement mismatch")
            active.remove(k);retired+=1
    if pending or not prior:raise ValueError("Incomplete relief witness")
    return {"unique_tiles":len(prior),"visits":visits,"unique_roles":dict(roles),"resident_instance_peak":peak,"resident_batch_peak":batches,"retired":retired,"resident_tiles_at_log_end":len(active),"visual_review_required":True,"release_eligible":False}

def inspect_coverage(text,*,include_cells=False):
    if "LANTERN_COVER_GAP " in text:raise ValueError("Missing source or invalid registered overlay")
    active_batches=defaultdict(dict); prior={}; retired=0; restored=0; counts=Counter()
    active_tiles=set();resident_peak=0;instance_peak=0;batch_peak=0;
    tile_visits=0; repeated_admissions=0; total_admissions=0
    for line in text.splitlines():
        b=re.search(BATCH,line)
        t=re.search(TILES,line)
        r=re.search(RETIRE,line)
        if b:
            x,y,role,variant,source,material,count,pose,collision,rooted=b.groups()
            k=(int(x),int(y)); role=int(role); count=int(count);slot=(role,int(variant or 0))
            if role not in ROLES or not 0<count<=72 or collision!="0" or rooted!=("0" if role==3 else "1"):
                raise ValueError("Invalid role, physics, or native motion receipt")
            if slot[1] not in (0,1) or (role>=2 and slot[1]!=0) or (role==3 and variant is None):raise ValueError("Invalid variant")
            source_class,derivative=ROLES[role]
            expected=(f"/Game/Foundry/Scans/Moss/rock_moss_set_01_2k/Materials/{derivative}.{derivative}" if role==3 else f"/Game/Foundry/RuntimeFoliage/LivingGround/{derivative}.{derivative}")
            if not source.startswith(f"/Game/Foundry/Scans/{source_class}/") or material!=expected:
                raise ValueError("Wrong exact scan/derived material")
            if k in active_tiles or slot in active_batches[k] or any(v[0]==source for v in active_batches[k].values()):raise ValueError("Duplicate resident cover variant")
            active_batches[k][slot]=(source,material,count,pose)
        elif t:
            x,y,canonical,offers,added,budget,roots,rocks,ground=map(int,t.groups()[:9]); k=x,y
            retry_stats=tuple(map(int,t.groups()[9:14])) if t.group(10) is not None else None
            habitat_stats=tuple(map(int,t.groups()[14:18])) if t.group(15) is not None else None
            if k in active_tiles or not (budget==72 and 0<=added<=min(offers,budget) and offers<=144):
                raise ValueError("Invalid tile count or duplicate admission")
            if added+roots+rocks+ground>offers or (added<budget and added+roots+rocks+ground!=offers):
                raise ValueError("Incomplete placement accounting")
            if retry_stats is not None:
                attempts,retry_added,root_tries,rock_tries,ground_tries=retry_stats
                processed=added+roots+rocks+ground
                if not processed<=attempts<=3*processed or attempts!=added+root_tries+rock_tries+ground_tries or not 0<=retry_added<=added:
                    raise ValueError("Invalid bounded retry accounting")
            byrole=active_batches.pop(k,{})
            if len(byrole)>6 or sum(v[2] for v in byrole.values())!=added:raise ValueError("Missing registered native batch records")
            if habitat_stats is not None:
                core_offers,dominant,core_count,fringe_count=habitat_stats
                if retry_stats is None or not 0<=core_offers<=offers or dominant!=int(offers>0 and core_offers*5>=offers*2):
                    raise ValueError("Invalid actual core habitat accounting")
                measured_core=measured_fringe=0
                for (role,variant),v in byrole.items():
                    if role not in (0,1):continue
                    main=bool(dominant) if variant==0 else not bool(dominant)
                    leaf=v[0].rsplit('/',1)[-1].split('.',1)[0]
                    expected=(re.fullmatch(r"grass_medium_01_(large|tall)_[a-c]_LOD0",leaf) if main else
                              re.fullmatch(r"grass_medium_01_(?:mid_[a-c]|small_[a-b]|tiny_[a-f])_LOD0",leaf)) if role==0 else (
                              leaf in ("fern_02_b","fern_02_c") if main else leaf in ("fern_02_a","fern_02_d"))
                    if not expected:raise ValueError("Wrong actual core/fringe scan source")
                    if main:measured_core+=v[2]
                    else:measured_fringe+=v[2]
                if (core_count,fringe_count)!=(measured_core,measured_fringe):raise ValueError("Core/fringe source count mismatch")
            identity=(canonical,offers,added,roots,rocks,ground,retry_stats,habitat_stats,byrole)
            tile_visits+=1; total_admissions+=added
            if k in prior:
                repeated_admissions+=added
                if prior[k]!=identity:raise ValueError("Re-entry changed decorative identities")
                restored+=1
            else:
                prior[k]=identity
                counts["added"]+=added
                if canonical==0 and added:counts["filled_bare_tiles"]+=1
                if added:counts["inhabited_tiles"]+=1
                if retry_stats is not None:
                    counts["attempts"]+=retry_stats[0];counts["retry_added"]+=retry_stats[1]
                if habitat_stats is not None:
                    counts["core_offers"]+=habitat_stats[0];counts["core_grass_fern"]+=habitat_stats[2];counts["fringe_grass_fern"]+=habitat_stats[3]
                for slot,v in byrole.items():counts[ROLES[slot[0]][0]]+=v[2]
            if added:active_tiles.add(k)
            resident_peak=max(resident_peak,len(active_tiles))
            instance_peak=max(instance_peak,sum(prior[t][2] for t in active_tiles))
            batch_peak=max(batch_peak,sum(len(prior[t][-1]) for t in active_tiles))
            if resident_peak>225 or instance_peak>16200 or batch_peak>1350:raise ValueError("Resident cover budget exceeded")
        elif r:
            x,y,n,remaining=map(int,r.groups()); k=x,y
            if k not in active_tiles or remaining!=0 or n!=len(prior[k][-1]):
                raise ValueError("Cover retirement missing/retained or wrong count")
            active_tiles.remove(k);retired+=1
    if active_batches or not prior:raise ValueError("Incomplete tile coverage witness")
    result={"unique_tiles":len(prior),"tile_visits":tile_visits,"repeated_tile_visits":tile_visits-len(prior),
            "repeated_instance_admissions":repeated_admissions,"total_instance_admissions":total_admissions,
            "retired":retired,"restored":restored,
            "counts":dict(counts),"resident_tiles_at_log_end":len(active_tiles),
            "resident_tile_peak":resident_peak,"resident_instance_peak":instance_peak,"resident_batch_peak":batch_peak,
            "native_captured":True,"visual_review_required":True,"release_eligible":False}
    if "LANTERN_RELIEF_" in text:result["relief"]=inspect_relief(text)
    if include_cells:
        cells={}
        for (x,y),v in prior.items():
            roles=Counter()
            for slot,item in v[-1].items():roles[ROLES[slot[0]][0]]+=item[2]
            cells[f"{x},{y}"]={"canonical":v[0],"added":v[2],"roles":dict(roles)}
        result["cells"]=cells
    return result


def compare_routes(baseline,candidate):
    """Same ordered native route, exact matched-cell canonical count at minimum.
    Does not prove canonical pose/physics, visual quality or rendered wind.
    Require those independent native gates plus actual performance receipts.
    """
    import statistics
    def route(text):
        rows=re.findall(r"LANTERN_ROUTE command=(\S+) ok=(\d+)",text)
        if not rows or any(ok!="1" for _,ok in rows):raise ValueError("Missing or failed actual native route")
        return [command for command,_ in rows]
    if route(baseline)!=route(candidate):raise ValueError("Native route commands do not match")
    a=inspect_coverage(baseline,include_cells=True);b=inspect_coverage(candidate,include_cells=True)
    ac=a.pop("cells");bc=b.pop("cells");common=sorted(set(ac)&set(bc))
    if not common or any(ac[k]["canonical"]!=bc[k]["canonical"] for k in common):
        raise ValueError("Missing matching cells or canonical plant counts differ")
    delta=[bc[k]["added"]-ac[k]["added"] for k in common]
    def totals(cells):
        role=Counter()
        for k in common:role.update(cells[k]["roles"])
        return {"instances":sum(cells[k]["added"] for k in common),"roles":dict(role),
                "bare_cells":sum(cells[k]["added"]==0 for k in common)}
    return {"status":"MATCHED_DENSITY_PENDING_VISUAL_REVIEW" if set(ac)==set(bc) else "PARTIAL_MATCH_PENDING_REVIEW",
            "baseline":a,"candidate":b,"matched_unique_cells":len(common),"baseline_only":len(set(ac)-set(bc)),
            "candidate_only":len(set(bc)-set(ac)),"matched_baseline":totals(ac),"matched_candidate":totals(bc),
            "changed_cells":{"more":sum(v>0 for v in delta),"less":sum(v<0 for v in delta),"same":sum(v==0 for v in delta),
                             "median_delta":statistics.median(delta)},"visual_review_required":True,"release_eligible":False}


MATURE_FORMS=frozenset((101,102,103,202,203,302))
YOUNG_OR_NON_TREE_FORMS=frozenset((0,201,301))
CONIFER_FORMS=frozenset((101,102,103))
BROADLEAF_FORMS=frozenset((202,203,302))

def mature_path(species,variant):
    name=f"Tree_{species}_01_{variant}"
    return f"/Game/Megaplant_Library/Tree_{species}/Tree_{species}_01/{name}.{name}"

DEFAULT_ADMISSION={
    **{mature_path("Norway_Spruce",v):("conifer",MATURE_FORMS) for v in "ABC"},
    **{mature_path("European_Aspen",v):("broadleaf",BROADLEAF_FORMS) for v in "ABC"},
}
def mature_region_mix(single_generation,additional_admission=None):
    """Actual mature source counts, reconciled against immutable native draw receipts.
    Future species require an explicit exact package/form admission from qualified
    native asset evidence; a name that looks like a Hornbeam is not an admission.
    Unknown rows remain visible in every accounting layer, and block qualification.
    """
    admission=dict(DEFAULT_ADMISSION)
    for path,(kind,forms) in (additional_admission or {}).items():
        forms=frozenset(forms)
        if path in admission or kind not in ("broadleaf","conifer") or not forms or not forms<=MATURE_FORMS:
            raise ValueError("Invalid additional source/form admission")
        if kind=="broadleaf" and not forms<=BROADLEAF_FORMS:
            raise ValueError("Additional broadleaf cannot replace canonical conifers")
        if not re.fullmatch(r"/Game/[A-Za-z0-9_/]+\.[A-Za-z0-9_]+",path):
            raise ValueError("Additional source must be an exact object path")
        admission[path]=(kind,forms)
    regions=defaultdict(Counter);variants=defaultdict(set);native=Counter();regional=Counter();unknown=Counter()
    def kind(form,asset):
        record=admission.get(asset)
        return record[0] if record and form in record[1] else "unknown"
    for form,asset,count in re.findall(r"LANTERN_MIXED_MATURE form=(\d+) native_source=(\S+) count=(\d+)",single_generation):
        f,n=int(form),int(count)
        if f in YOUNG_OR_NON_TREE_FORMS or n<=0:raise ValueError("Invalid native mature roster count/form")
        native[(f,asset)]+=n
    for form,asset,x,y,count in re.findall(r"LANTERN_REGION role=form(\d+) asset=(\S+) cell=(-?\d+),(-?\d+) count=(\d+)",single_generation):
        f,n=int(form),int(count)
        if f in YOUNG_OR_NON_TREE_FORMS:continue
        if n<=0:raise ValueError("Invalid mature region count")
        k=int(x),int(y);label=kind(f,asset)
        regions[k][label]+=n;variants[k].add(asset);regional[(f,asset)]+=n
        if label=="unknown":unknown[(f,asset)]+=n
    if not regions or not native:raise ValueError("Missing actual mature region or draw counts")
    reconciled=native==regional
    unmatched=[{"form":f,"asset":asset,"native":native[f,asset],"regional":regional[f,asset]}
               for f,asset in sorted(set(native)|set(regional)) if native[f,asset]!=regional[f,asset]]
    rows=[{"region":list(k),"broadleaf":c["broadleaf"],"conifer":c["conifer"],"unknown":c["unknown"],
           "total":sum(c.values()),"variants":len(variants[k])} for k,c in sorted(regions.items())]
    return {"regions":rows,"mixed":sum(bool(r["broadleaf"] and r["conifer"] and not r["unknown"]) for r in rows),
            "broadleaf_only":sum(bool(r["broadleaf"] and not r["conifer"] and not r["unknown"]) for r in rows),
            "conifer_only":sum(bool(r["conifer"] and not r["broadleaf"] and not r["unknown"]) for r in rows),
            "unknown_regions":sum(bool(r["unknown"]) for r in rows),"unknown_count":sum(unknown.values()),
            "unknown_sources":[{"form":f,"asset":asset,"count":n} for (f,asset),n in sorted(unknown.items())],
            "native_mature_total":sum(native.values()),"regional_mature_total":sum(regional.values()),
            "reconciled":reconciled,"unmatched":unmatched,
            "complete":reconciled and not unknown}

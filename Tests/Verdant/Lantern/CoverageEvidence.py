"""Native coverage receipts: actual registered tile/asset/pose identity.
A successful capture does not establish a beautiful forest or final performance.
"""
from collections import defaultdict, Counter
import re

ROLES={0:("Grass","MI_LivingGrass"),1:("Fern","MI_LivingFern"),2:("Flower","MI_LivingFlower")}
TILES=r"LANTERN_COVER_TILE tile=(-?\d+),(-?\d+) canonical=(\d+) offers=(\d+) added=(\d+) budget=(\d+) root_or_lane=(\d+) rock_or_grass=(\d+) ground_rejected=(\d+)"
BATCH=r"LANTERN_COVER_BATCH tile=(-?\d+),(-?\d+) role=(\d+) source=(\S+) material=(\S+) count=(\d+) pose=([0-9a-f]+) collision=(\d+) rooted=(\d+)"
RETIRE=r"LANTERN_COVER_RETIRE tile=(-?\d+),(-?\d+) batches=(\d+) remaining=(\d+)"

def inspect_coverage(text):
    if "LANTERN_COVER_GAP " in text:raise ValueError("Missing source or invalid registered overlay")
    active_batches=defaultdict(dict); prior={}; retired=0; restored=0; counts=Counter()
    active_tiles=set()
    for line in text.splitlines():
        b=re.search(BATCH,line)
        t=re.search(TILES,line)
        r=re.search(RETIRE,line)
        if b:
            x,y,role,source,material,count,pose,collision,rooted=b.groups()
            k=(int(x),int(y)); role=int(role); count=int(count)
            if role not in ROLES or not 0<count<=72 or collision!="0" or rooted!="1":raise ValueError("Invalid role, physics, or rooted-wind receipt")
            source_class,derivative=ROLES[role]
            if f"/Game/Foundry/Scans/{source_class}/" not in source or f"/LivingGround/{derivative}.{derivative}" not in material:
                raise ValueError("Wrong exact scan/derived material")
            if k in active_tiles or role in active_batches[k]:raise ValueError("Duplicate resident cover role")
            active_batches[k][role]=(source,material,count,pose)
        elif t:
            x,y,canonical,offers,added,budget,roots,rocks,ground=map(int,t.groups()); k=x,y
            if k in active_tiles or not (budget==72 and 0<=added<=min(offers,budget) and offers<=144):
                raise ValueError("Invalid tile count or duplicate admission")
            if added+roots+rocks+ground>offers or (added<budget and added+roots+rocks+ground!=offers):
                raise ValueError("Incomplete placement accounting")
            byrole=active_batches.pop(k,{})
            if sum(v[2] for v in byrole.values())!=added:raise ValueError("Missing registered native batch records")
            identity=(canonical,offers,added,roots,rocks,ground,byrole)
            if k in prior:
                if prior[k]!=identity:raise ValueError("Re-entry changed decorative identities")
                restored+=1
            else:
                prior[k]=identity
                counts["added"]+=added
                if canonical==0 and added:counts["filled_bare_tiles"]+=1
                if added:counts["inhabited_tiles"]+=1
                for role,v in byrole.items():counts[ROLES[role][0]]+=v[2]
            if added:active_tiles.add(k)
        elif r:
            x,y,n,remaining=map(int,r.groups()); k=x,y
            if k not in active_tiles or remaining!=0 or n!=len(prior[k][-1]):
                raise ValueError("Cover retirement missing/retained or wrong count")
            active_tiles.remove(k);retired+=1
    if active_batches or not prior:raise ValueError("Incomplete tile coverage witness")
    return {"unique_tiles":len(prior),"retired":retired,"restored":restored,
            "counts":dict(counts),"resident_tiles_at_log_end":len(active_tiles),
            "native_captured":True,"visual_review_required":True,"release_eligible":False}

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

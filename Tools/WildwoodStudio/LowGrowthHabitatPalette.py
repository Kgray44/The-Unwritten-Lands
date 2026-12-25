"""Source-authoring proposal vocabulary for distinct low-growth habitats.
No world insertion, vendor SKU inference, ecological field estimation, or
promotion. Numeric intervals are provisional fictional authoring constraints,
not measured botanical tolerances or asset dimensions.
"""
from __future__ import annotations
from dataclasses import dataclass
from pathlib import Path
import argparse,hashlib,json,math
import VegetationRegistry as V

@dataclass(frozen=True)
class Policy:
    layer:str
    kind:str
    contexts:tuple[str,...]
    moisture:tuple[float,float]
    light:tuple[float,float]
    canopy:tuple[float,float]
    substrates:tuple[str,...]=()
    water:str|None=None
    distance:tuple[float,float]|None=None
    disturbance:tuple[float,float]|None=None
    organic:tuple[float,float]|None=None
    season:str|None=None
    containment:bool=False
    notes:str=""

# Exactly separate provisional site filters. A source family name is a label,
# not a scientifically authenticated species identity or automatic biome role.
POLICIES={
"Plant_Wood_Anemone":Policy("E","flower",("woodland","woodland_edge"),(.35,.82),(.18,.65),(.30,.88),("acidic_organic","woodland_loam"),season="spring",notes="Under deciduous spring openings; not summer meadow or permanent shade."),
"Plant_Bilberry":Policy("E","berry",("woodland","woodland_edge","heath"),(.25,.78),(.18,.75),(.15,.85),("acidic_organic",),notes="Acidic woodland/heath berry colonies; not all forest ground."),
"Plant_Lingonberry":Policy("E","berry",("woodland","heath"),(.18,.65),(.22,.80),(.10,.80),("acidic_organic",),notes="Acidic lower shrublet colonies; native source scale must distinguish this from bilberry."),
"Plant_Bracken_Fern":Policy("E","fern",("woodland","woodland_edge"),(.35,.85),(.15,.75),(.15,.85),("acidic_organic","woodland_loam"),notes="Frond colonies, not turf; preserve existing fern clearance/art."),
"Plant_Dandelion":Policy("E","flower",("open_meadow","disturbed_edge"),(.18,.72),(.60,1.),(0.,.32),disturbance=(.25,1.),notes="Sunny disturbed openings and diverse meadow edges, not blanket closed canopy."),
"Plant_Narrow_Leaved_Pepperwort":Policy("E","forb",("open_meadow","disturbed_edge"),(.10,.58),(.62,1.),(0.,.30),disturbance=(.35,1.),notes="Open dryish disturbance candidate from source label; authenticate botanical identity before scientific claim."),
"Plant_Lavender":Policy("E","flower",("open_meadow","dryland"),(.08,.44),(.72,1.),(0.,.20),("sand","rocky_mineral","dry_loam"),notes="Exposed drier floral niche; no arbitrary wet woodland use."),
"Plant_Bulrush":Policy("E","emergent-herb",("freshwater_margin",),(.76,1.),(.45,1.),(0.,.45),("wet_mineral","wet_organic"),water="freshwater",distance=(0.,2.),notes="Wet bank only under current dry-root owner. Standing-water roots need separate demonstrated water-plant authority."),
"Plant_Dry_Common_Reeds":Policy("E","emergent-herb",("freshwater_margin",),(.55,.96),(.55,1.),(0.,.40),("wet_mineral","wet_organic"),water="freshwater",distance=(0.,5.),notes="Tall reed stands above wet margin, not short lawn grass."),
"Plant_Sand_Verbena":Policy("E","flower",("coastal_dune",),(.05,.48),(.65,1.),(0.,.20),("sand",),water="marine",distance=(0.,200.),notes="Explicit exposed sandy coast, not inland lake substituted for sea."),
"Shrub_Beach_Rose":Policy("D","shrub",("coastal_dune","coastal_scrub"),(.12,.62),(.58,1.),(0.,.35),("sand","rocky_mineral"),water="marine",distance=(0.,200.),notes="Coastal scrub candidate, not default Hanami flowers or forest ground."),
"Shrub_European_Spindle":Policy("D","shrub",("woodland_edge","woodland"),(.30,.75),(.25,.80),(.10,.70),("woodland_loam",),notes="Tall shrub/edge thicket; true native 3D extent before clearance."),
"Shrub_Heather":Policy("D","shrub",("heath","woodland_edge"),(.12,.60),(.48,1.),(0.,.45),("acidic_organic",),notes="Open acidic heath mosaic; not treated as flower or grass."),
"Shrub_Arroyo_Willow":Policy("D","shrub",("freshwater_margin",),(.55,.95),(.45,1.),(0.,.50),("wet_mineral","wet_organic"),water="freshwater",distance=(0.,8.),notes="Large riparian shrub source; true native canopy envelope and drainage clearance required."),
"Tree_Common_Hazel":Policy("D","shrub",("woodland","woodland_edge"),(.30,.78),(.25,.74),(.15,.78),("woodland_loam",),notes="Spreading midstory thicket, not scaled mature tree or carpet."),
"Tree_Elder":Policy("D","shrub",("woodland_edge","disturbed_edge"),(.42,.86),(.38,.85),(.05,.62),("woodland_loam","wet_organic"),organic=(.4,1.),disturbance=(.20,1.),notes="Productive disturbance/edge shrub distinct from deep canopy."),
"Plant_Stinging_Nettle":Policy("E","nettle",("woodland_edge","disturbed_edge"),(.42,.88),(.30,.90),(0.,.70),("woodland_loam","wet_organic"),organic=(.50,1.),disturbance=(.25,1.),notes="Nutrient-rich disturbance/edge patch, not carpet grass."),
"Plant_Small_Balsam":Policy("E","forb",("woodland","disturbed_edge"),(.45,.87),(.18,.65),(.20,.85),("woodland_loam","wet_organic"),disturbance=(.28,1.),containment=True,notes="Restricted contained authoring trial; invasive behavior must not be inferred or spread globally."),
"Shrub_Japanese_Knotweed":Policy("E","forb",("freshwater_margin","disturbed_edge"),(.45,.88),(.48,1.),(0.,.45),("wet_mineral","wet_organic","woodland_loam"),water="freshwater",distance=(0.,12.),disturbance=(.50,1.),containment=True,notes="Restricted tall herbaceous disturbed stand, not shrub canopy or unlimited invasive scatter."),
"Shrub_Greasewood":Policy("D","shrub",("dryland",),(.03,.38),(.65,1.),(0.,.20),("saline_mineral","dry_loam"),notes="Distinct dryland mineral niche; hold in current temperate forest without explicit mapped domain."),
}

def registry_proposal(family):
    p=POLICIES.get(family)
    if p is None:return None
    ranges={"soil_moisture":list(p.moisture),"sunlight":list(p.light),"canopy":list(p.canopy),"slope":[0.,.45]}
    for key,value in (("water_distance_m",p.distance),("disturbance",p.disturbance),("soil_organic",p.organic)):
        if value is not None:ranges[key]=list(value)
    # The proposal is deliberately unbound. Native motion data must decide
    # mechanism and actual package eligibility separately; this is intent only.
    r=dict(layer=p.layer,kind=p.kind,family=None,species=family.replace("_"," "),role=None,habitat=ranges,motion="skeletal_branch")
    return V.proposal(r)

def support(family,site):
    p=POLICIES.get(family);reasons=[]
    if p is None:reasons.append("unknown_family")
    elif not isinstance(site,dict):reasons.append("missing_measured_site")
    else:
        if site.get("context") not in p.contexts:reasons.append("explicit_mapped_context")
        if site.get("dry_contact") is not True:reasons.append("dry_root_owner_only")
        if p.substrates and site.get("substrate") not in p.substrates:reasons.append("explicit_substrate")
        if p.water is not None and site.get("water_kind")!=p.water:reasons.append("explicit_water_body")
        if p.season is not None and site.get("season")!=p.season:reasons.append("explicit_season")
        if p.containment and site.get("explicit_contained_research") is not True:reasons.append("contained_research_required")
        for key,(lo,hi) in registry_proposal(family)["habitat"].items():
            v=site.get(key)
            if type(v) not in (int,float) or not math.isfinite(v) or not lo<=v<=hi:reasons.append(key)
    return dict(family=family,habitat_candidate=not reasons,held_by=reasons,placement_authorized=False,ordinary_default=False,release_eligible=False)

def inventory_candidates(report):
    if not isinstance(report,dict) or report.get("source_packages_unchanged") is not True or not isinstance(report.get("selected_families"),dict):raise ValueError("Exact native source metadata receipt required")
    out=[]
    for family,f in sorted(report["selected_families"].items()):
        if family not in POLICIES:continue
        prim=f.get("primary_meshes");reps=f.get("representative_readbacks")
        if not isinstance(prim,list) or not isinstance(reps,list) or not prim:raise ValueError("Explicit native variant roster required")
        objects={x["object"]:x for x in prim}
        if len(objects)!=len(prim):raise ValueError("Duplicate native object")
        if len({x["object"]for x in reps})!=len(reps) or any(x["object"]not in objects for x in reps):raise ValueError("Representative outside exact actual roster")
        p=POLICIES[family]
        out.append(dict(family=family,proposal=registry_proposal(family),authored_contexts=list(p.contexts),authored_substrates=list(p.substrates),authored_water_kind=p.water,authored_season=p.season,contained_research_required=p.containment,notes=p.notes,
            actual_registry_variant_count=len(prim),metadata_readback_count=len(reps),actual_variant_objects=[dict(object=x["object"],class_name=x.get("class_name"),hard_graph=x.get("hard_graph"),all_graph=x.get("all_graph"))for x in prim],
            actual_representatives=[dict(object=x["object"],class_name=x.get("class_name"),reference_bounds_cm=x.get("reference_bounds_cm"),bone_count=x.get("bone_count"),wind_enabled=x.get("wind_enabled"),wind_group_count=x.get("wind_group_count"),native_motion=x.get("native_motion"),native_assembled_bounds_verified=False)for x in reps],
            integration_candidate=False,qualified=False,preview=False,ordinary_default=False,release_eligible=False))
    return out

def main():
    a=argparse.ArgumentParser(description=__doc__);a.add_argument("--native-report",nargs=2,action="append",required=True,metavar=("FILE","SHA256"));a.add_argument("--output",type=Path);x=a.parse_args()
    rows=[];pins=[]
    for filename,pin in x.native_report:
        p=Path(filename).resolve();actual=V.seal(p)
        if actual!=pin:raise ValueError("Native report hash differs")
        obj=json.loads(p.read_bytes())
        if obj.get("release_eligible") is not False or obj.get("publication_authority") is not False:raise ValueError("Private inventory source-only receipt required")
        rows.extend(inventory_candidates(obj));pins.append(dict(file=str(p),sha256=actual))
    if len({z["family"]for z in rows})!=len(rows):raise ValueError("Duplicate family: explicit versioned source conflict must be resolved first")
    result=dict(status="PRIVATE_LOW_GROWTH_HABITAT_PROPOSALS_PENDING_NATIVE_PLACEMENT",native_reports=pins,assets=rows,automatic_population=False,ordinary_default=False,release_eligible=False,publication_authority=False)
    if x.output:
        with x.output.open("x",encoding="utf-8")as f:json.dump(result,f,indent=2)
    else:print(json.dumps(dict(families=len(rows),actual_registry_variants=sum(z["actual_registry_variant_count"]for z in rows),metadata_representatives=sum(z["metadata_readback_count"]for z in rows),ordinary_default=False,release_eligible=False)))
if __name__=="__main__":main()

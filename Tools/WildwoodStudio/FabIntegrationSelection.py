"""Select exact native source candidates from the grouped Fab inventory.
No downloads, asset copy/save, native run, role replacement or release.
"""
from __future__ import annotations
import argparse,hashlib,json,math,re,sys
from pathlib import Path
from VegetationRegistry import need,seal,write_new

# Owner priorities are role requests, never source botanical or maturity claims.
PRIORITIES={
 "Tree_Silver_Birch":("B/C","secondary-canopy diversity",0),
 "Tree_Baltic_Pine":("B/C/D","canopy and sapling diversity",0),
 "Tree_European_Aspen":("D","actual native sapling",0),
 "Tree_Rowan":("B/C/D","midstory and regeneration",0),
 "Tree_Black_Alder":("B/C/D","wet woodland gradient",1),
 "Tree_Goat_Willow":("C/D","riparian and regeneration",1),
 "Tree_European_Ash":("B/C","mature woodland diversity",1),
 "Tree_Black_Poplar":("B/C","riparian canopy",1),
 "Plant_Bracken_Fern":("E","fern colonies distinct from grass",0),
 "Tree_Common_Hazel":("D","understory thickets",0),
 "Tree_Elder":("D","understory and edge",0),
 "Plant_Bilberry":("D/E","low shrubs and heath cover",0),
 "Plant_Lingonberry":("D/E","low shrubs and heath cover",0),
 "Plant_Dry_Common_Reeds":("E","dry reed bank fringe",1),
 "Shrub_Heather":("D/E","heath/edge, not universal forest",1),
 "Plant_Small_Balsam":("E","herbaceous layer",1),
 "Plant_Stinging_Nettle":("E","herbaceous disturbance",1),
 "Shrub_Arroyo_Willow":("D","potential riparian shrub",2),
 "Tree_Cottonwood":("B/C","riparian canopy",2),
 "Tree_Ginkgo":("B/C","fictional signature lineage only",2),
 "Plant_Lavender":("E","open or signature floral niche",2),
}
def read(p):return json.loads(Path(p).read_bytes())
def ordered_reach(edges,start,hard):
    seen=set();pending=[start];missing=set()
    while pending:
        q=pending.pop()
        if q in seen:continue
        seen.add(q)
        row=edges.get(q)
        if row is None:missing.add(q);continue
        for x in (row["hard"] if hard else sorted(set(row["hard"])|set(row["soft"]))):
            if not x.startswith("/Script/"):pending.append(x)
    return sorted(seen),sorted(missing)
def stable_id(package,donors):
    return hashlib.sha256(("fab-native-v1|"+package+"|"+"|".join(sorted(donors))).encode()).hexdigest()[:16]
def proposed_layer(family,package):
    requested,note,rank=PRIORITIES.get(family,("","unmapped owner role",9))
    # Sapling in actual named original pack/path is source identity only; it is
    # not a measured age. Render height/root and actual ecology remain separate.
    if "Sapling" in package and "D" in requested:return "D",note,rank
    return requested,note,rank
def select(report,stage,wrapper):
    need(report["status"]=="ACTUAL_GROUPED_FAB_NATIVE_CLASSES_AND_REPRESENTATIVE_METADATA_PENDING_OPTICAL" and report["source_packages_unchanged"] and not report["release_eligible"],"actual grouped native inventory only")
    need(wrapper["status"]=="ACTUAL_GROUPED_FAB_NATIVE_INVENTORY_COMPLETE_PENDING_SPECIES_OPTICAL_AND_PHYSICAL" and wrapper["native_exit"]==0 and wrapper["staged_originals_unchanged"] and wrapper["retention_before"]==wrapper["retention_after"] and not wrapper["release_eligible"],"actual wrapper terminal only")
    source={x["path"]:x for x in stage["stage_files"]};external={x["package"]:x for x in wrapper["native_external_closure"]}
    edges=report["dependency_edges"];rows=[];groups=[]
    for name,f in sorted(report["selected_families"].items(),key=lambda kv:(PRIORITIES.get(kv[0],(None,None,9))[2],kv[0])):
        readbacks={x["object"]:x for x in f["representative_readbacks"]}
        variants=[]
        for x in f["primary_meshes"]:
            package=x["package"];obj=x["object"];donors=x["matching_donors"];layer,note,rank=proposed_layer(name,package)
            observed=readbacks.get(obj);hard,hard_missing=ordered_reach(edges,package,True);all_paths,all_missing=ordered_reach(edges,package,False)
            paths=[];holds=[]
            for q in hard:
                if q.startswith("/Game/"):
                    rel="Content/"+q.removeprefix("/Game/")+".uasset";item=source.get(rel)
                    if not item or not set(item["matching_donors"])&set(donors):holds.append("missing_or_mixed_hard:"+q);continue
                    paths.append(dict(package=q,path=rel,bytes=item["bytes"],sha256=item["sha256"],matching_donors=item["matching_donors"]))
                elif q not in external:holds.append("unsealed_external:"+q)
            if hard_missing or not x["hard_graph"]["pristine"]:holds.append("hard_dependency_graph_incomplete")
            if all_missing or not x["all_graph"]["pristine"]:holds.append("all_dependency_graph_incomplete")
            if not observed or observed.get("status")!="ACTUAL_PRIMARY_REFERENCE_READBACK_PENDING_OPTICAL_AND_PHYSICAL":holds.append("actual_mesh_metadata_not_measured")
            if observed and observed.get("status")=="ACTUAL_PRIMARY_REFERENCE_READBACK_PENDING_OPTICAL_AND_PHYSICAL":
                try:
                    need(observed["package"]==package and observed["class_name"]==x["class_name"],"actual native object")
                    b=observed["reference_bounds_cm"];need(len(b["dimensions"])==3 and all(type(v) in (int,float) and math.isfinite(v) and v>0 for v in b["dimensions"]) and math.isfinite(b["min_z"]),"actual mesh bounds")
                    need(observed["slots"] and all(q["material"].split(".",1)[0] in hard for q in observed["slots"]),"actual material slots in hard closure")
                except (KeyError,TypeError,ValueError):holds.append("actual_geometry_or_material_slots_incomplete")
            woody=bool(layer and layer[0] in "ABC")
            if woody:
                if not observed or not (x["class_name"]=="SkeletalMesh" and observed.get("native_wind_metadata_count")==1 and observed.get("wind_enabled") is True and observed.get("branch_parent_count",0)>=2 and 0<observed.get("trunk_group_count",0)<observed.get("wind_group_count",0) and observed.get("ground_cover") is False):holds.append("actual_woody_branch_metadata_not_qualified")
            status="CANDIDATE_FOR_EXACT_PRIVATE_PHYSICAL_OPTICAL_TRIAL" if not holds and layer else "HOLD_SOURCE_OR_ROLE"
            row=dict(candidate_id=stable_id(package,donors),family=name,object=obj,package=package,actual_class=x["class_name"],official_donors=donors,
                     requested_layer=layer or None,requested_niche=note,priority=rank,status=status,holds=sorted(set(holds)),reference_only_metadata=observed,
                     native_hard_content_seals=paths,native_hard_external_seals=[external[q] for q in hard if q in external],all_dependency_packages=all_paths,
                     actual_render_bounds_verified=False,actual_physical_root_contact=False,actual_motion_verified=False,canonical_role_binding=None,default_allowed=False)
            variants.append(row);rows.append(row)
        assembly=[dict(package=x["package"],object=x["object"],actual_class=x["class_name"],official_donors=x["matching_donors"],hard_graph=x["hard_graph"],all_graph=x["all_graph"]) for x in f["assembly_sources"]]
        # No fake mesh dimensions for PVE source graphs. No primary asset is
        # fabricated from an instance-block mesh name.
        groups.append(dict(family=name,primary_variant_count=len(variants),ready_for_trial=sum(x["status"].startswith("CANDIDATE") for x in variants),
             route="DIRECT_PRIMARY_CANDIDATES" if variants else ("NEEDS_NATIVE_VARIANT_AUTHORING" if assembly else "HOLD_NO_PRIMARY_OR_ASSEMBLY"),
             native_assembly_sources=assembly,instance_mesh_count=len(f["instance_meshes"])))
    rows.sort(key=lambda x:(x["priority"],not x["status"].startswith("CANDIDATE"),x["family"],x["package"]))
    return dict(status="PRIVATE_NATIVE_SOURCE_SELECTION_PENDING_ACTUAL_OWNER_INTEGRATION",candidate_rows=rows,families=groups,
                selection_contract="No automatic role binding; one existing ecology/terrain owner, actual contact and render/motion qualification required",release_eligible=False,publication_authority=False)
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--report",required=True,type=Path);p.add_argument("--stage",required=True,type=Path);p.add_argument("--wrapper",required=True,type=Path);p.add_argument("--out",required=True,type=Path)
    a=p.parse_args();r=read(a.report);s=read(a.stage);w=read(a.wrapper)
    need(w["native_report_sha256"]==seal(a.report) and w["admission_sha256"]==seal(a.stage)==r["admission_sha256"],"exact actual source evidence")
    out=select(r,s,w);out.update(report_sha256=seal(a.report),stage_sha256=seal(a.stage),wrapper_sha256=seal(a.wrapper));write_new(a.out,out)
if __name__=="__main__":main()

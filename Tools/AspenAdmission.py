"""Fail-closed optional owner-native Aspen private package admission."""
from pathlib import Path
import json,math,re
ROOT="Content/Megaplant_Library/Tree_European_Aspen/"
TREE=ROOT+"Tree_European_Aspen_01/Tree_European_Aspen_01_"
MESHES={TREE+v+".uasset" for v in "ABCD"}
SKELETONS={TREE+v+"_Skeleton.uasset" for v in "ABCD"}
MATERIALS={ROOT+"Materials/MI_European_Aspen_"+v+".uasset" for v in ("Bark_01","Foliage_01","Sapling_Foliage")}
REQUIRED=MESHES|SKELETONS|MATERIALS
MASTER="/ProceduralVegetationEditor/SampleAssets/Materials/MasterMaterials/MA_Foliage_Trees"
RUNTIME_MASTER="/Game/Megaplant_Library/RuntimeMaterials/SampleAssets/Materials/MasterMaterials/MA_Foliage_Trees"
SOURCE=Path(__file__).resolve().parent/"Verdant/Lantern/AspenSource.json"
def check(condition,description):
    if not condition:raise ValueError("Private Aspen: "+description)
def validate(raw,files):
    rows={r["package"]:r for r in files if r["package"].startswith(ROOT)}
    receipt=raw.get("aspen_derivation")
    if not rows and receipt is None:return False
    signed=json.loads(SOURCE.read_text(encoding="utf8"))
    source={r["package"]:r for r in signed["source_files"]}
    check(isinstance(receipt,dict),"native derivation missing")
    check(receipt.get("post_exit_parking_verified") is True and re.fullmatch(r"[0-9a-f]{64}",receipt.get("author_log_sha256","")),"actual native editor termination and exact post-exit parking proof")
    check(receipt.get("source_master")==MASTER and receipt.get("runtime_master")==RUNTIME_MASTER,"source/runtime material parent identity")
    check(receipt.get("native_meshes")==4 and receipt.get("retained_dynamic_wind")==4 and receipt.get("reparented_instances")==3 and receipt.get("source_unchanged") is True and receipt.get("editor_dependencies")==[] and receipt.get("shader_errors")==0,"actual native geometry/material/wind/dependency/shader acceptance")
    check(set(receipt.get("runtime_packages",[]))==set(rows) and REQUIRED<=set(rows)<=set(source),"complete actual runtime source closure")
    for path,row in rows.items():
        ref=source[path]
        check(row.get("source_sha256")==ref["source_sha256"] and row.get("source_bytes")==ref["source_bytes"],"source provenance "+path)
        check(isinstance(row.get("derived"),bool) and row["derived"]==(path in REQUIRED),"derivation type "+path)
        if path in REQUIRED:check(row["sha256"]!=row["source_sha256"],"required changed runtime package "+path)
        else:check(row["sha256"]==row["source_sha256"] and row["bytes"]==row["source_bytes"],"unchanged source dependency "+path)
    excluded=receipt.get("excluded_author_packages",[])
    check(len(excluded)==len(source)-len(rows) and {r["package"] for r in excluded}==set(source)-set(rows) and all(r==source[r["package"]] for r in excluded),"exact excluded private author source inventory")
    assets=receipt.get("mesh_audit",[])
    check(len(assets)==8 and {r["package"] for r in assets}==MESHES|SKELETONS,"four actual source mesh/skeleton pair signatures")
    for r in assets:
        p=r["package"];row=rows[p];sig=r.get("signature",{})
        check(r.get("metadata_removed",0)>0 and r.get("source_sha256")==row["source_sha256"] and r.get("runtime_sha256")==row["sha256"],"native metadata derivation "+p)
        check(sig.get("class")==("SkeletalMesh" if p in MESHES else "Skeleton"),"native source asset class "+p)
        check(not any("ProceduralVegetationLink" in x for x in r.get("preserved",{}).values()),"editor authoring metadata still present "+p)
        if p in MESHES:
            check(any("DynamicWindSkeletalData" in x for x in r.get("preserved",{}).values()),"actual native wind metadata "+p)
            check(sig.get("dynamic_wind_enabled") is True and isinstance(sig.get("dynamic_wind_object"),str) and sig["dynamic_wind_object"],"native authored wind data identity "+p)
            deferred=sig.get("protected_native_fields_deferred")
            check(isinstance(deferred,list) and len(set(deferred))==len(deferred) and set(deferred)<={"SimulationGroupBones","BoneChains","AuthoredBoneStructure"},"protected native field disclosure "+p)
            bounds=sig.get("bounds",[])
            check(len(bounds)==6 and all(isinstance(x,(float,int)) and math.isfinite(x) for x in bounds) and min(bounds[3:])>0 and sig.get("height_cm")==bounds[5]*2 and sig.get("skeleton") and sig.get("materials") and sig.get("dynamic_wind_groups"),"actual native model bounds/materials/simulation groups "+p)
    trial=receipt.get("branch_influence_trial")
    if trial is not None:
        from Verdant.Lantern.AspenBranchInfluence import MATURE,consistent
        targets={TREE+v+".uasset" for v in MATURE}
        check(isinstance(trial,dict) and trial.get("source_unchanged") is True and trial.get("fresh_verified") is True
              and re.fullmatch(r"[0-9a-f]{64}",trial.get("prior_receipt_sha256",""))
              and set(trial.get("changed_packages",[]))==targets and len(trial.get("specimens",[]))==3
              and {x["package"] for x in trial["specimens"]}==targets,"exact independently reopened branch-only trial")
        for x in trial["specimens"]:
            p=x["package"];row=rows[p];audit=next(r for r in assets if r["package"]==p);sig=audit["signature"]
            witness=x.get("native_geometry_and_binding",{});geometry=witness.get("geometry",{})
            check(x.get("before")==sig["dynamic_wind_groups"] and consistent(x["before"],x["after"])
                  and x.get("runtime_sha256")==row["sha256"] and x["runtime_sha256"]!=x.get("previous_runtime_sha256")
                  and re.fullmatch(r"[0-9a-f]{64}",x.get("previous_runtime_sha256",""))
                  and witness.get("bounds")==sig["bounds"] and witness.get("skeleton")==sig["skeleton"] and witness.get("materials")==sig["materials"]
                  and isinstance(geometry.get("vertices"),int) and geometry["vertices"]>0
                  and isinstance(geometry.get("triangles"),int) and geometry["triangles"]>0
                  and re.fullmatch(r"[0-9a-f]{64}",geometry.get("geometry_digest","")),"native three mature branch metadata-only proof "+p)
    mats=receipt.get("material_audit",[])
    check(len(mats)==3 and {r["package"] for r in mats}==MATERIALS,"three actual source material derivations")
    for r in mats:
        row=rows[r["package"]]
        check(r.get("overrides_preserved") is True and r.get("source_sha256")==row["source_sha256"] and r.get("runtime_sha256")==row["sha256"],"actual source parameter provenance")
    check(not any(x.startswith("/ProceduralVegetationEditor/") or "/PVE_" in x for x in receipt.get("external_dependencies",[])),"external editor reference")
    return True

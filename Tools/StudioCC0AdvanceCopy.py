"""Advance isolated Studio source after native grade rejection and actual CC0 transfer.
Preserve the exact actual failed wrapper, native log/images, existing
licensed/private asset receipt and earlier comparisons. No native launch.
"""
from __future__ import annotations
import argparse,json,os,re,shutil
from pathlib import Path,PurePosixPath
import StudioProject as S
from StudioRepairCopy import exact_bytes,write_known,sha,verify_assets
from StudioNative import foreign_native
ORIGIN="5289585ea13dda83181c92876362dd8b35e5a473"
BASE="4c9abc5ad91f6e8141fadde10b25c95d3ade5318"
PRIOR="professional-base"
PRIOR_COPY="b80f2d022127d148f6f788583cb1f4e09bc8861956d7893b2e8379be300834b7"
TRANSFER="121f2e492eb103633f30e5c584fbc094f6f3f7316d16f2a6bd90055cb71b793c"
PINS={"baseline-result.json":"d0c1908ceab5b3217b7ef75e2ec1292900f7e2a59f88434be4de4f05f945040c",
"baseline-Game.log":"bbbf1244d1630993e738c7420f6363bb10a3719cec6609751794dc0f4a878eb8",
"baseline-replay-result.json":"98807646818b4e533091a521a6781d7a338fa70b2fcd4c272d0139a08e74cbd9",
"grade-result.json":"cb45a9b8df11763f3ff28a2b331e3a00c65f1c5bd7a3c3ebd962281baaec2b46",
"grade-Game.log":"7f9cf49463c42f306bc23b0e6a85dce3df15a5ca27522d85d80292f2dd021ea7",
"matched-grade.json":"c379cd97b800cd803b106e9a25aefd3107407d2b86ca3ebdcdf429bd9f13b0cb"}
EXPECTED={
"Source/UnwrittenLands/WildwoodStudio/StudioCC0TrialCatalog.h",
"Source/UnwrittenLands/WildwoodStudio/StudioCC0TrialNative.h",
"Source/UnwrittenLands/WildwoodStudio/StudioGroundLifeNative.h",
"Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp",
"Tests/WildwoodStudio/CC0TrialEvidence.py",
"Tests/WildwoodStudio/TestCC0TrialSource.py",
"Tests/WildwoodStudio/TestWindBatchEvidence.py",
"Tests/WildwoodStudio/WindBatchEvidence.py",
"Tools/StudioCC0Transfer.py",
"Tools/StudioCC0TrialCatalog.py",
"Tools/StudioNative.py",
"Tools/StudioProfessionalEvidenceReplay.py",
"Tools/WildwoodStudio/CC0FBXNativePalette.json",
"Tools/StudioCC0AdvanceCopy.py",
}
def require(ok,why):
    if not ok:raise RuntimeError(why)
def advance(commit,attempt):
    require(S.git("rev-parse","HEAD").strip()==commit and not S.git("status","--porcelain") and re.fullmatch("[a-f0-9]{40}",commit) and re.fullmatch("[a-z0-9-]{1,24}",attempt),"Exact clean combined source required")
    copy=S.PROJECT_ROOT/ORIGIN[:12];work=copy/"Project";receipt=S.regular(copy,copy/"studio-copy.json")
    old=json.loads(receipt.read_text());prior_hash=sha(receipt)
    require(prior_hash==PRIOR_COPY and old["source"]==BASE and S.source_identity(BASE,work)==old["source_tree_sha256"],"Exact previously qualified input changed")
    for name,field in (("UnwrittenLands.uproject","project_sha256"),("Config/DefaultEngine.ini","private_renderer_sha256")):
        require(sha(S.regular(work,work/name))==old[field],"Actual project/renderer changed")
    author=old["repair"]["ground_author"]
    require(sha(S.regular(S.ROOT,Path(author["receipt"])))==author["receipt_sha256"] and len(author["verified_packages"])==2,"Exact additive author receipt changed")
    for row in author["verified_packages"]:
        asset=S.regular(work,work/row["relative_path"]);require(asset.stat().st_size==row["bytes"] and sha(asset)==row["sha256"],"Exact authorized ground package changed")
    files={key:S.regular(S.ROOT,S.ROOT/"Evidence"/(f"studio-native-{BASE[:8]}-{PRIOR}-{key.removeprefix('baseline-')}" if key.startswith("baseline-") else f"studio-native-{BASE[:8]}-professional-grade-{key.removeprefix('grade-')}" if key.startswith("grade-") else "studio-professional-4c9-grade-comparison.json")) for key in PINS}
    require({k:sha(p) for k,p in files.items()}==PINS,"Actual prior baseline/grade evidence bytes changed")
    failed=json.loads(files["baseline-result.json"].read_text());base=json.loads(files["baseline-replay-result.json"].read_text());grade=json.loads(files["grade-result.json"].read_text())
    matched=json.loads(files["matched-grade.json"].read_text())
    require(failed["status"]=="FAIL" and failed["error"]=="Actual source budget/metadata mismatch" and base["offline_reaudit_only"] is True and base["original_result_sha256"]==PINS["baseline-result.json"],"Original failed wrapper and corrected allocation scope must remain")
    for proof,variant,log in ((base,False,files["baseline-Game.log"]),(grade,True,files["grade-Game.log"])):
        require(proof["source"]==BASE and proof["copy_receipt_sha256"]==prior_hash and proof["status"]=="LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW" and proof["editor_exit"]==proof["game_exit"]==0 and proof["actual_lighting"]["reference_grade"] is variant and proof["actual_shared_wind"]["renderer_capacity_error"] is False,"Actual prior route proof differs")
        require("STUDIO_REVIEW_LOCAL PASS" in log.read_text(errors="replace"),"Actual terminal route missing")
        for row in proof["images"].values():require(sha(S.regular(S.ROOT,Path(row["file"])))==row["sha256"],"Actual prior screenshot changed")
    require(base["editor_dll_sha256"]==grade["editor_dll_sha256"]==sha(S.regular(work,work/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll")),"Exact retired same native DLL changed")
    require(matched["source"]==BASE and matched["same_actual_dll"] is True and matched["art_accepted"] is False and matched["baseline_receipt_sha256"]==PINS["baseline-replay-result.json"] and matched["reference_receipt_sha256"]==PINS["grade-result.json"] and matched["comparison_profile"]=="grade","Exact rejected grade diagnostic required")
    sidecar=S.regular(copy,copy/"cc0-native-transfer-8fe47887.json")
    imported=json.loads(sidecar.read_text())
    require(sha(sidecar)==TRANSFER and imported["target_source"]==BASE and imported["target_copy_receipt_sha256"]==prior_hash and imported["runtime_registered"] is False and imported["runtime_render_contact_motion"]=="NOT_RUN" and imported["candidate_lod0_count"]==28 and imported["mesh_count"]==31 and len(imported["private_files"])==59,"Exact verified additive private CC0 transfer required")
    actual={}
    for row in imported["private_files"]:
        asset=S.regular(work,work/row["package"])
        require(asset.stat().st_size==row["bytes"] and sha(asset)==row["sha256"],"Actual transferred private CC0 bytes changed")
        actual[row["package"]]=row
    require({p.relative_to(work).as_posix() for p in (work/"Content/Foundry/StudioCC0").rglob("*") if p.is_file()}==set(actual),"Unexpected transferred private subtree")
    rows=[row.split("\t",1) for row in S.git("diff","--name-status",BASE,commit).splitlines()]
    changed={name for _,name in rows}
    require(changed==EXPECTED and all(mode in ("A","M") for mode,name in rows),"Unreviewed combined files: "+str(sorted(changed^EXPECTED)))
    require(shutil.disk_usage(S.ROOT).free>=S.FLOOR,"D reserve")
    assets=verify_assets(work,old);history=copy/"source-repair-history"/(BASE[:12]+"--"+commit[:12]);history.mkdir(parents=True)
    before=receipt.read_bytes();exact_bytes(history/"studio-copy.before.json",before)
    for name,path in files.items():exact_bytes(history/("prior-"+name),path.read_bytes())
    stamp=S.regular(work,work/"Intermediate/GenesisBuild.h");stamp_before=stamp.read_bytes()
    require(stamp_before==f'#pragma once\nnamespace Genesis::RunningBuild {{ inline constexpr auto Title=TEXT("Studio {PRIOR}"); inline constexpr auto Revision=TEXT("{BASE[:8]}"); }}\n'.encode("ascii"),"Prior exact native build stamp changed")
    exact_bytes(history/"GenesisBuild.before.h",stamp_before)
    operations=[]
    for mode,name in rows:
        target=S.regular(work,work.joinpath(*PurePosixPath(name).parts),present=mode=="M")
        old_blob=S.git("show",BASE+":"+name,raw=True) if mode=="M" else None
        require((mode=="M" and target.read_bytes()==old_blob) or (mode=="A" and not target.exists()),"Prior source changed: "+name)
        new_blob=S.git("show",commit+":"+name,raw=True)
        if old_blob is not None:exact_bytes(history/"before"/name,old_blob)
        operations.append((target,old_blob,new_blob))
    for target,old_blob,new_blob in operations:write_known(target,new_blob,old_blob)
    write_known(stamp,f'#pragma once\nnamespace Genesis::RunningBuild {{ inline constexpr auto Title=TEXT("Studio {attempt}"); inline constexpr auto Revision=TEXT("{commit[:8]}"); }}\n'.encode("ascii"),stamp_before)
    updated={**old,"source":commit,"source_tree_sha256":S.source_identity(commit,work),"repair":{**old["repair"],"previous_source":BASE,"previous_copy_receipt_sha256":prior_hash,"prior_grade_native_evidence":PINS,"cc0_transfer":{"receipt":str(sidecar),"sha256":TRANSFER,"runtime_qualified":False},"prior_visual_status":"GRADE_ONLY_REJECTED_ACTUAL_BASE_TECHNICAL_PASS","changed_paths":sorted(changed),"verified_assets":assets,"ground_author":author}}
    body=json.dumps(updated,indent=2,sort_keys=True).encode("utf8");write_known(receipt,body,before);exact_bytes(history/"studio-copy.after.json",body)
    return updated
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--sha",required=True);p.add_argument("--attempt",required=True);p.add_argument("--owner-exact-visual-advance-reviewed",action="store_true",required=True)
    a=p.parse_args();os.environ["UNWRITTEN_D_BUILD"]="1";import Package as P
    with P.lock("worker"):
        require(not P.playing() and not foreign_native() and not P.ACTIVE.exists() and not P.PENDING.exists(),"Existing player/native/queue active")
        print(json.dumps(advance(a.sha,a.attempt),indent=2))
if __name__=="__main__":main()

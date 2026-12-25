"""Advance isolated Studio source after native CC0 appearance and strict CPD failure.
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
BASE="45be8d28171307a0eeca410fcd950b715867e96f"
PRIOR="cc0-appearance"
PRIOR_COPY="62465ce75a77c8bb2e6605dfe862666f1e98e83b0fc5e8ddaf4bc9aeb6df9a3e"
TRANSFER="121f2e492eb103633f30e5c584fbc094f6f3f7316d16f2a6bd90055cb71b793c"
PINS={"result.json":"f00a2e5514d0bf64467e90228534771331951d4d78bc7d93258cfb51e0cea491",
"Game.log":"ed0a0129b2823b4b94fe55f32c81a8177db31ba19f8585b3ec87b8f5fc464683",
"Editor.log":"670a5d4873648188357eae0d1fffe2537fb05ac79f02f4f16d9383585eaea12b"}
EXPECTED={
"Source/UnwrittenLands/Radiance/Raster.cpp",
"Source/UnwrittenLands/WildwoodStudio/CC0ProductionSources.h",
"Source/UnwrittenLands/WildwoodStudio/ForestArt.h",
"Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp",
"Source/UnwrittenLands/WildwoodStudio/StudioCC0ProductionTextures.h",
"Source/UnwrittenLands/WildwoodStudio/StudioCC0TrialNative.h",
"Source/UnwrittenLands/WildwoodStudio/StudioLightingStudy.cpp",
"Source/UnwrittenLands/WildwoodStudio/StudioLightingStudy.h",
"Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp",
"Tests/WildwoodStudio/ArtEvidence.py",
"Tests/WildwoodStudio/CC0FreshBounds20261224.h",
"Tests/WildwoodStudio/CC0ProductionEvidence.py",
"Tests/WildwoodStudio/CC0TrialEvidence.py",
"Tests/WildwoodStudio/ForestCC0Production.cpp",
"Tests/WildwoodStudio/TestCC0ProductionSource.py",
"Tests/WildwoodStudio/TestCrownAdmissionSource.py",
"Tests/WildwoodStudio/TestStudioLightTransport.py",
"Tests/WildwoodStudio/TestStudioReferenceGrade.py",
"Tools/StudioNative.py",
"docs/returns/studio-cc0-production-ecology-20261224.md",
"docs/returns/studio-light-transport-20261224.md",
"Tools/StudioCC0ProductionAdvanceCopy.py",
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
    files={name:S.regular(S.ROOT,S.ROOT/"Evidence"/f"studio-native-{BASE[:8]}-{PRIOR}-{name}") for name in PINS}
    require({k:sha(p) for k,p in files.items()}==PINS,"Actual prior appearance evidence bytes changed")
    failed=json.loads(files["result.json"].read_text());raw=files["Game.log"].read_text(errors="replace")
    require(failed["source"]==BASE and failed["status"]=="FAIL" and failed["error"]=="Actual private CC0 rooted seat movement/collider state differs" and failed["editor_exit"]==failed["game_exit"]==0 and failed["copy_receipt_sha256"]==prior_hash and failed["cc0_transfer_sha256"]==TRANSFER,"Original genuine CPD failed wrapper must remain")
    require("Result: Succeeded" in files["Editor.log"].read_text(errors="replace") and "STUDIO_REVIEW_LOCAL PASS" in raw and raw.count("STUDIO_CC0_TRIAL_BEGIN transfer="+TRANSFER+" actual=40 lod0_sources=28 alternate_lod_excluded=3 textures=22")==2 and raw.count("full_2k=1")==2 and "skinning buffer reached max capacity" not in raw,"Actual prior technical route/texture evidence missing")
    require(failed["editor_dll_sha256"]==sha(S.regular(work,work/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll")),"Retired actual DLL changed")
    for row in failed["images"].values():require(sha(S.regular(S.ROOT,Path(row["file"])))==row["sha256"],"Actual prior screenshot changed")
    sidecar=S.regular(copy,copy/"cc0-native-transfer-8fe47887.json")
    imported=json.loads(sidecar.read_text())
    require(sha(sidecar)==TRANSFER and imported["target_source"]=="4c9abc5ad91f6e8141fadde10b25c95d3ade5318" and imported["target_copy_receipt_sha256"]=="b80f2d022127d148f6f788583cb1f4e09bc8861956d7893b2e8379be300834b7" and old["repair"]["cc0_transfer"]["sha256"]==TRANSFER and imported["runtime_registered"] is False and imported["runtime_render_contact_motion"]=="NOT_RUN" and imported["candidate_lod0_count"]==28 and imported["mesh_count"]==31 and len(imported["private_files"])==59,"Exact verified additive private CC0 transfer required")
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
    updated={**old,"source":commit,"source_tree_sha256":S.source_identity(commit,work),"repair":{**old["repair"],"previous_source":BASE,"previous_copy_receipt_sha256":prior_hash,"prior_appearance_native_evidence":PINS,"cc0_transfer":{"receipt":str(sidecar),"sha256":TRANSFER,"runtime_qualified":False},"prior_visual_status":"CC0_APPEARANCE_ROUTE_REAL_CPD_WRAPPER_FAIL_PRESERVED","changed_paths":sorted(changed),"verified_assets":assets,"ground_author":author}}
    body=json.dumps(updated,indent=2,sort_keys=True).encode("utf8");write_known(receipt,body,before);exact_bytes(history/"studio-copy.after.json",body)
    return updated
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--sha",required=True);p.add_argument("--attempt",required=True);p.add_argument("--owner-exact-visual-advance-reviewed",action="store_true",required=True)
    a=p.parse_args();os.environ["UNWRITTEN_D_BUILD"]="1";import Package as P
    with P.lock("worker"):
        require(not P.playing() and not foreign_native() and not P.ACTIVE.exists() and not P.PENDING.exists(),"Existing player/native/queue active")
        print(json.dumps(advance(a.sha,a.attempt),indent=2))
if __name__=="__main__":main()

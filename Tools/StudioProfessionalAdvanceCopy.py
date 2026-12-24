"""Advance isolated Studio source after exact same-DLL lighting comparison.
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
BASE="a5fbb23713b35269f1110a3e2c686d8dcc59b76f"
PRIOR="living-baseline2"
PRIOR_COPY="204b831b107a4dda214532fddbfcdabd9ad46b58c52e0189df91548a645d1497"
PINS={
"baseline-result.json":"06150c863af620c4978fbc8e67fc7f5f25a4cb5cb1b92e536b184906c7a654b3",
"baseline-Game.log":"78d694b71903db9f4f8e649ef02f234cabc86567bd3fb4c2a06cf388b3603c56",
"key-result.json":"839bad3ba8851794e45045d433b587999e454dfbadbc1a2b8e0c763557fe83e4",
"key-Game.log":"8348b3584b990f3a503a062d5b671acbcb21b710063cef59803382b53411e6ab",
"matched-replay.json":"3fad1ab105ddad46b126c0f684eca8f5d26ac1820a20c95b4ddb2c3cd2ab3a2d"}
EXPECTED={
"Source/UnwrittenLands/UI/WayfinderLens.cpp",
"Source/UnwrittenLands/Verdant/Zephyr/GroundContactUE.h",
"Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp",
"Source/UnwrittenLands/WildwoodStudio/ForestArtNative.h",
"Source/UnwrittenLands/WildwoodStudio/StudioGroundLife.h",
"Source/UnwrittenLands/WildwoodStudio/StudioGroundLifeNative.h",
"Source/UnwrittenLands/WildwoodStudio/StudioLightingStudy.cpp",
"Source/UnwrittenLands/WildwoodStudio/StudioLightingStudy.h",
"Source/UnwrittenLands/WildwoodStudio/StudioWindBudget.h",
"Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp",
"Tests/WildwoodStudio/StudioGroundLife.cpp",
"Tests/WildwoodStudio/StudioLifeEvidence.py",
"Tests/WildwoodStudio/StudioWindBudget.cpp",
"Tests/WildwoodStudio/TestLightingCompareSchema.py",
"Tests/WildwoodStudio/TestSharedWindSource.py",
"Tests/WildwoodStudio/TestStudioGroundLifeSource.py",
"Tests/WildwoodStudio/TestStudioLifeEvidence.py",
"Tests/WildwoodStudio/TestStudioReferenceGrade.py",
"Tests/WildwoodStudio/TestWindBatchEvidence.py",
"Tests/WildwoodStudio/WindBatchEvidence.py",
"Tools/StudioLightingCompare.py",
"Tools/StudioNative.py",
"docs/returns/studio-reference-grade-20261224.md",
"docs/returns/studio-shared-wind-budget-20261224.md",
"docs/returns/wildwood-studio-ground-life-20261224.md",
"Tools/StudioProfessionalAdvanceCopy.py",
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
    files={key:S.regular(S.ROOT,S.ROOT/"Evidence"/(f"studio-native-{BASE[:8]}-{PRIOR}-{key.removeprefix('baseline-')}" if key.startswith("baseline-") else f"studio-native-{BASE[:8]}-living-key-{key.removeprefix('key-')}" if key.startswith("key-") else "studio-a5fbb-key-comparison-replay.json")) for key in PINS}
    require({k:sha(p) for k,p in files.items()}==PINS,"Actual prior same-DLL evidence bytes changed")
    base=json.loads(files["baseline-result.json"].read_text());key=json.loads(files["key-result.json"].read_text())
    matched=json.loads(files["matched-replay.json"].read_text())
    for proof,profile,log in ((base,"baseline",files["baseline-Game.log"]),(key,"reference_key",files["key-Game.log"])):
        require(proof["source"]==BASE and proof["copy_receipt_sha256"]==prior_hash and proof["status"]=="LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW" and proof["editor_exit"]==proof["game_exit"]==0 and proof["actual_lighting"]["profile"]==profile,"Actual prior route proof differs")
        require("STUDIO_REVIEW_LOCAL PASS" in log.read_text(errors="replace"),"Actual terminal route missing")
        for row in proof["images"].values():require(sha(S.regular(S.ROOT,Path(row["file"])))==row["sha256"],"Actual prior screenshot changed")
    require(base["editor_dll_sha256"]==key["editor_dll_sha256"]==sha(S.regular(work,work/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll")),"Exact retired same native DLL changed")
    require(matched["source"]==BASE and matched["same_actual_dll"] is True and matched["art_accepted"] is False and matched["baseline_receipt_sha256"]==PINS["baseline-result.json"] and matched["reference_receipt_sha256"]==PINS["key-result.json"] and len(matched["scenes"])==2,"Exact matched actual diagnostic required")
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
    updated={**old,"source":commit,"source_tree_sha256":S.source_identity(commit,work),"repair":{**old["repair"],"previous_source":BASE,"previous_copy_receipt_sha256":prior_hash,"matched_key_native_evidence":PINS,"prior_visual_status":"LIVING_TECHNICAL_ROUTE_PASS_FURTHER_VISUAL_WORK","changed_paths":sorted(changed),"verified_assets":assets,"ground_author":author}}
    body=json.dumps(updated,indent=2,sort_keys=True).encode("utf8");write_known(receipt,body,before);exact_bytes(history/"studio-copy.after.json",body)
    return updated
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--sha",required=True);p.add_argument("--attempt",required=True);p.add_argument("--owner-exact-visual-advance-reviewed",action="store_true",required=True)
    a=p.parse_args();os.environ["UNWRITTEN_D_BUILD"]="1";import Package as P
    with P.lock("worker"):
        require(not P.playing() and not foreign_native() and not P.ACTIVE.exists() and not P.PENDING.exists(),"Existing player/native/queue active")
        print(json.dumps(advance(a.sha,a.attempt),indent=2))
if __name__=="__main__":main()

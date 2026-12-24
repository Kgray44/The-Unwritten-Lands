"""Advance the independent Studio source after actual dense route replay.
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
BASE="c5bb4106e2ad13906735a786fa6acb811e032d4c"
PRIOR="dense-layered2"
PRIOR_COPY="d50001d4e5005db2b205a16208243a593d9c2779af5361c9d4fa56435f27a5c4"
PINS={"result.json":"d7fb3663a35c03f7f55f9b84a6589988efd96376deeeb13bd3c9bbffcca5712a",
      "Game.log":"e85dcdf7d5c8bde177a9dece0b19c212141aae0395d8283d6522cf0fc7f9d58e",
      "Editor.log":"7648c462860d00d440403ecd98a02751aaeea82505f4c3041af1058a9c93f473",
      "replay-result.json":"20bcd0dcedf8f9d391a66f3b97246bdac1565d005a3c1da8d5acb03977ccc4af"}
SOURCE={
"Source/UnwrittenLands/Spindrift.cpp","Source/UnwrittenLands/Spindrift.h","Source/UnwrittenLands/Verdant/Zephyr/GroundContactUE.h",
"Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp","Source/UnwrittenLands/WildwoodStudio/StudioGroundLife.h","Source/UnwrittenLands/WildwoodStudio/StudioGroundLifeNative.h",
"Source/UnwrittenLands/WildwoodStudio/StudioLightingStudy.h","Source/UnwrittenLands/WildwoodStudio/StudioLightingStudy.cpp","Source/UnwrittenLands/WildwoodStudio/ForestArt.h","Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp","Source/UnwrittenLands/WildwoodStudio/ForestEcology.h"}
TESTS={"Tests/WildwoodStudio/StudioGroundLife.cpp","Tests/WildwoodStudio/StudioLifeEvidence.py","Tests/WildwoodStudio/TestStudioGroundLifeSource.py","Tests/WildwoodStudio/TestStudioLifeEvidence.py","Tests/WildwoodStudio/TestStudioLightingStudy.py","Tests/WildwoodStudio/ForestArt.cpp","Tests/WildwoodStudio/ForestEcology.cpp","Tests/WildwoodStudio/ForestGroundMass.cpp","Tests/WildwoodStudio/ScannedBounds20261224.h","Tests/WildwoodStudio/TestEcologySource.py","Tests/WildwoodStudio/TestGroundMassSource.py","Tests/WildwoodStudio/ArtEvidence.py","Tests/WildwoodStudio/ForestAlderUnderwood.cpp","Tests/WildwoodStudio/TestAlderUnderwoodSource.py","Tests/WildwoodStudio/TestStudioPackageSource.py"}
TOOLS={"Tools/StudioNative.py","Tools/StudioCurtainEvidenceReplay.py","Tools/StudioLivingAdvanceCopy.py","Tools/StudioLightingCompare.py","Tools/StudioCC0Transfer.py","Tools/StudioPackage.py","Tools/PlayStudioPackage.ps1","Tools/WildwoodStudio/CC0FBXNativePalette.json"}
DOCS={"docs/returns/wildwood-studio-ground-life-20261224.md","docs/returns/studio-lighting-reference-key-20261224.md","docs/returns/wildwood-studio-ecological-hierarchy-20261224.md"}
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
    files={k:S.regular(S.ROOT,S.ROOT/"Evidence"/f"studio-native-{BASE[:8]}-{PRIOR}-{k}") for k in PINS}
    require({k:sha(p) for k,p in files.items()}==PINS,"Actual prior evidence bytes changed")
    failed=json.loads(files["result.json"].read_text());proof=json.loads(files["replay-result.json"].read_text())
    require(failed["status"]=="FAIL" and failed["error"]=="Duplicate native frames" and failed["editor_exit"]==failed["game_exit"]==0,"Original actual wrapper failure changed")
    require(proof["source"]==BASE and proof["copy_receipt_sha256"]==prior_hash and proof["status"]=="LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW" and proof["original_result_sha256"]==PINS["result.json"] and proof["offline_reaudit_only"] is True and proof["identical_opaque_cold_curtain"] is True and proof["editor_exit"]==proof["game_exit"]==0,"Exact offline re-audited actual route missing")
    require("STUDIO_REVIEW_LOCAL PASS" in files["Game.log"].read_text(errors="replace"),"Actual prior native route terminal missing")
    for row in proof["images"].values():require(sha(S.regular(S.ROOT,Path(row["file"])))==row["sha256"],"Actual previous screenshot changed")
    require(sha(S.regular(work,work/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll"))==proof["editor_dll_sha256"],"Exact retired prior native DLL changed")
    rows=[row.split("\t",1) for row in S.git("diff","--name-status",BASE,commit).splitlines()]
    changed={name for _,name in rows};expected=SOURCE|TESTS|TOOLS|DOCS
    require(changed==expected and all(mode in ("A","M") for mode,name in rows),"Unreviewed combined files; exact scope differs: "+str(sorted(changed^expected)))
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
    updated={**old,"source":commit,"source_tree_sha256":S.source_identity(commit,work),"repair":{**old["repair"],"previous_source":BASE,"previous_copy_receipt_sha256":prior_hash,"dense_native_evidence":PINS,"prior_visual_status":"DENSE_TECHNICAL_ROUTE_PASS_FURTHER_VISUAL_WORK","changed_paths":sorted(changed),"verified_assets":assets,"ground_author":author}}
    body=json.dumps(updated,indent=2,sort_keys=True).encode("utf8");write_known(receipt,body,before);exact_bytes(history/"studio-copy.after.json",body)
    return updated
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--sha",required=True);p.add_argument("--attempt",required=True);p.add_argument("--owner-exact-visual-advance-reviewed",action="store_true",required=True)
    a=p.parse_args();os.environ["UNWRITTEN_D_BUILD"]="1";import Package as P
    with P.lock("worker"):
        require(not P.playing() and not foreign_native() and not P.ACTIVE.exists() and not P.PENDING.exists(),"Existing player/native/queue active")
        print(json.dumps(advance(a.sha,a.attempt),indent=2))
if __name__=="__main__":main()

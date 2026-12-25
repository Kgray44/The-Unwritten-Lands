"""Repair exact combined Studio native compile failure without altering behavior.
Preserve the exact actual failed compiler result, native log, existing
licensed/private asset receipt and earlier comparisons. No native launch.
"""
from __future__ import annotations
import argparse,json,os,re,shutil
from pathlib import Path,PurePosixPath
import StudioProject as S
from StudioRepairCopy import exact_bytes,write_known,sha,verify_assets
from StudioNative import foreign_native
ORIGIN="5289585ea13dda83181c92876362dd8b35e5a473"
BASE="0407ca49ce06081424b78929444ee9625bb10198"
PRIOR="living-baseline"
PRIOR_COPY="2eca30966d4a1ee1dc1c82e370b1a86052ca403e7b8b07042949e3559f8f8ca7"
PINS={"result.json":"da4d376c95628184af529a73b3ada168e43fdbe446ef7bcebdb65b856251ba57","Editor.log":"ce64e091388553dff4fe6ef34ce360049b8cb5c2343baa33175dce2d1126ea5c"}
SOURCE={"Source/UnwrittenLands/Spindrift.cpp","Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp"}
TESTS={"Tests/WildwoodStudio/TestStudioGroundLifeSource.py"}
TOOLS={"Tools/StudioLivingRepairCopy.py"}
DOCS=set()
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
    failed=json.loads(files["result.json"].read_text());native=files["Editor.log"].read_text(errors="replace")
    require(failed["status"]=="FAIL" and failed["error"]=="Actual native compile failed" and failed["editor_exit"]==6 and failed["source"]==BASE and failed["copy_receipt_sha256"]==prior_hash,"Actual combined compile failure receipt changed")
    require("Result: Failed" in native and "illegal else without matching if" in native and "SampleGround': function does not take 3 arguments" in native,"Actual compiler evidence changed")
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
    updated={**old,"source":commit,"source_tree_sha256":S.source_identity(commit,work),"repair":{**old["repair"],"previous_source":BASE,"previous_copy_receipt_sha256":prior_hash,"living_combined_failed_compile_evidence":PINS,"prior_visual_status":"DENSE_TECHNICAL_ROUTE_PASS_FURTHER_VISUAL_WORK","changed_paths":sorted(changed),"verified_assets":assets,"ground_author":author}}
    body=json.dumps(updated,indent=2,sort_keys=True).encode("utf8");write_known(receipt,body,before);exact_bytes(history/"studio-copy.after.json",body)
    return updated
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--sha",required=True);p.add_argument("--attempt",required=True);p.add_argument("--owner-exact-visual-advance-reviewed",action="store_true",required=True)
    a=p.parse_args();os.environ["UNWRITTEN_D_BUILD"]="1";import Package as P
    with P.lock("worker"):
        require(not P.playing() and not foreign_native() and not P.ACTIVE.exists() and not P.PENDING.exists(),"Existing player/native/queue active")
        print(json.dumps(advance(a.sha,a.attempt),indent=2))
if __name__=="__main__":main()

"""Narrow, verified source update of the dedicated Studio project after actual native asset-admission failure.

The complete previous receipt, failed native admission, source files and build stamp are
archived. No Content, private artist source, existing normal project, existing
build pointers or native worker files are overwritten. All retained private/LFS
bytes are rehashed before source update. Reuse compiled unaffected inputs in the
same D: project directory only; it is not an immutable diagnostic snapshot.
"""
from __future__ import annotations
import argparse,hashlib,json,os,re,shutil
from pathlib import Path,PurePosixPath
import StudioProject as S
from StudioNative import foreign_native

ORIGIN="5289585ea13dda83181c92876362dd8b35e5a473"
BASE="1a979a83b0d72d258536d0bb697abb72832722d6"
PRIOR_ATTEMPT="retry2"
EXPECTED_NATIVE={
    "Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp",
    "Source/UnwrittenLands/UI/WayfinderStudioReview.cpp",
    "Source/UnwrittenLands/Verdant/LanternPalette.cpp",
    "Source/UnwrittenLands/Verdant/LanternPalette.h",
}
EXPECTED_TOOLS={"Tools/StudioNative.py","Tools/StudioRepairCopy.py"}
def sha(path):
    h=hashlib.sha256()
    with path.open("rb") as f:
        while block:=f.read(4*1024**2):h.update(block)
    return h.hexdigest()

def exact_bytes(path,data):
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open("xb") as f:f.write(data)

def write_known(path,data,before):
    if before is None:
        if path.exists():raise RuntimeError("Unexpected new source file preserved")
        exact_bytes(path,data);return
    if not path.is_file() or path.read_bytes()!=before:raise RuntimeError("Existing source changed; preserve: "+str(path))
    part=path.with_name(path.name+".studio-repair-part")
    exact_bytes(part,data);os.replace(part,path)

def verify_assets(work,old):
    ticket,rows=S.private_ticket()
    if ticket!=old["private_ticket"]:raise RuntimeError("Private source ticket differs from exact copied revision")
    for row in rows:
        target=S.regular(work,work.joinpath(*S.LP.entry_name(row["package"]).parts))
        if target.stat().st_size!=row["bytes"] or sha(target)!=row["sha256"]:raise RuntimeError("Retained private input changed: "+str(target))
    for line in S.git("lfs","ls-files","-l",BASE).splitlines():
        digest,_,name=line.split(" ",2)
        p=S.regular(work,work.joinpath(*PurePosixPath(name).parts))
        if sha(p)!=digest:raise RuntimeError("Retained LFS input changed: "+name)
    for name,digest in S.LocalOutfit.BOUND.items():
        p=S.regular(work,work/S.LocalOutfit.TAILOR/name)
        if sha(p)!=digest:raise RuntimeError("Retained local garment changed")
    return {"private_files":len(rows),"private_bytes":sum(x["bytes"] for x in rows),"lfs_objects":old["lfs_objects"]}

def repair(commit,attempt):
    if S.git("rev-parse","HEAD").strip()!=commit or S.git("status","--porcelain"):raise RuntimeError("Exact clean repair source required")
    if not re.fullmatch("[a-f0-9]{40}",commit) or not re.fullmatch("[a-z0-9-]{1,24}",attempt):raise ValueError("Exact repair identity required")
    copy=S.PROJECT_ROOT/ORIGIN[:12];work=copy/"Project"
    original=S.regular(copy,copy/"studio-copy.json");old=json.loads(original.read_text())
    result=S.ROOT/"Evidence"/f"studio-native-{BASE[:8]}-{PRIOR_ATTEMPT}-result.json"
    log=S.ROOT/"Evidence"/f"studio-native-{BASE[:8]}-{PRIOR_ATTEMPT}-Game.log"
    failure=json.loads(result.read_text())
    if failure.get("source")!=BASE or failure.get("status")!="FAIL" or failure.get("editor_exit")!=0 or failure.get("copy_receipt_sha256")!=sha(original) or old.get("source")!=BASE or Path(old.get("project",""))!=work or not isinstance(failure.get("game_exit"),int):
        raise RuntimeError("Actual failed native admission/receipt mismatch")
    raw=log.read_text(errors="replace")
    for error in ("STUDIO_GROUND mode=exact_reference admitted=1","Native Studio DynamicWind subsystem unavailable","STUDIO_WORLD refused"):
        if error not in raw:raise RuntimeError("Actual native admission failure not present")
    mode_rows=[line.split("\t",1) for line in S.git("diff","--name-status",BASE,commit).splitlines()]
    changed={name for _,name in mode_rows}
    if changed & {name for name in changed if name.startswith("Source/")}!=EXPECTED_NATIVE or not EXPECTED_TOOLS<=changed:
        raise RuntimeError("Narrow native repair exact paths changed")
    for mode,name in mode_rows:
        if mode not in ("M","A") or name not in EXPECTED_NATIVE|EXPECTED_TOOLS and not (name.startswith("Tests/WildwoodStudio/") or name.startswith("docs/returns/wildwood-studio-") or name=="docs/returns/studio-crown-admission-repair-20261224.md"):
            raise RuntimeError("Unexpected non-source repair path: "+name)
    if S.source_identity(BASE,work)!=old["source_tree_sha256"]:raise RuntimeError("Original source tree changed")
    for rel,field in (("UnwrittenLands.uproject","project_sha256"),("Config/DefaultEngine.ini","private_renderer_sha256")):
        if sha(S.regular(work,work/rel))!=old[field]:raise RuntimeError("Original project/renderer changed")
    if shutil.disk_usage(S.ROOT).free<S.FLOOR:raise RuntimeError("D reserve")
    print("Rehashing retained exact private and LFS assets (no recopy)",flush=True)
    assets=verify_assets(work,old)
    history=copy/"source-repair-history"/(BASE[:12]+"--"+commit[:12]);history.mkdir(parents=True)
    old_receipt=original.read_bytes();exact_bytes(history/"studio-copy.before.json",old_receipt)
    exact_bytes(history/"failed-native-result.json",result.read_bytes())
    exact_bytes(history/"failed-native.log",log.read_bytes())
    stamp=S.regular(work,work/"Intermediate/GenesisBuild.h")
    before_stamp=stamp.read_bytes()
    expected_stamp=f'#pragma once\nnamespace Genesis::RunningBuild {{ inline constexpr auto Title=TEXT("Studio {PRIOR_ATTEMPT}"); inline constexpr auto Revision=TEXT("{BASE[:8]}"); }}\n'.encode("ascii")
    if before_stamp!=expected_stamp:raise RuntimeError("Unexpected prior runtime build stamp")
    exact_bytes(history/"GenesisBuild.before.h",before_stamp)
    # Validate all destination bytes before writing the first delta.
    operations=[]
    for mode,name in mode_rows:
        target=S.regular(work,work.joinpath(*PurePosixPath(name).parts),present=mode=="M")
        before=S.git("show",BASE+":"+name,raw=True) if mode=="M" else None
        if mode=="M" and target.read_bytes()!=before:raise RuntimeError("Changed prior source: "+name)
        if mode=="A" and target.exists():raise RuntimeError("Unexpected added path: "+name)
        after=S.git("show",commit+":"+name,raw=True)
        operations.append((name,target,before,after))
        if before is not None:exact_bytes(history/"before"/name,before)
    for name,target,before,after in operations:write_known(target,after,before)
    new_stamp=f'#pragma once\nnamespace Genesis::RunningBuild {{ inline constexpr auto Title=TEXT("Studio {attempt}"); inline constexpr auto Revision=TEXT("{commit[:8]}"); }}\n'.encode("ascii")
    write_known(stamp,new_stamp,before_stamp)
    new={**old,"source":commit,"source_tree_sha256":S.source_identity(commit,work),
         "repair":{"origin_source":ORIGIN,"previous_source":BASE,"previous_copy_receipt_sha256":hashlib.sha256(old_receipt).hexdigest(),
                   "failed_native_receipt_sha256":sha(result),"failed_native_log_sha256":sha(log),"changed_paths":sorted(changed),"verified_assets":assets}}
    data=json.dumps(new,indent=2,sort_keys=True).encode("utf8")
    write_known(original,data,old_receipt)
    exact_bytes(history/"studio-copy.after.json",data)
    return new

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument("--repair",action="store_true",required=True)
    parser.add_argument("--sha",required=True);parser.add_argument("--attempt",required=True)
    parser.add_argument("--owner-exact-source-repair-reviewed",action="store_true",required=True)
    a=parser.parse_args()
    os.environ["UNWRITTEN_D_BUILD"]="1"
    import Package as P
    with P.lock("worker"):
        if P.playing() or foreign_native() or P.ACTIVE.exists() or P.PENDING.exists():raise RuntimeError("Existing native/player/queue active; no repair")
        print(json.dumps(repair(a.sha,a.attempt),indent=2))
if __name__=="__main__":main()

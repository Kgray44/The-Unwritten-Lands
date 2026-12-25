"""Create a dedicated source/content game copy, not a normal release or worktree.

No UE process, cook, package, Git push or normal release pointer changes. The copy
contains no .git directory, credentials, previous Saved or intermediate trees.
The exact source checkout uses local Git and local LFS objects only. Licensed
art is admitted by the existing private Lantern manifest and stored only inside
the private D: project. An interrupted copy is retained for investigation.
"""
from __future__ import annotations
import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import stat
import subprocess as sp
import time

import LanternPrivate as LP
import LivingGroundAdmission
import LocalOutfit
import StudioSourceClosure

ROOT=Path(r"D:\UnwrittenLands")
REPO=Path(__file__).resolve().parents[1]
PROJECT_ROOT=ROOT/"WildwoodStudioRuntime"
STAGE=ROOT/"LanternLivingGroundStudy"
OUTFIT=ROOT/"Material-Practice-Resume"
FLOOR=30*1024**3
BUFFER=1024**2
RATE=64*1024**2

def pace(start,total):
    delay=total/RATE-(time.monotonic()-start)
    if delay>0:time.sleep(delay)

def sha(p):
    h=hashlib.sha256();start=time.monotonic();total=0
    with p.open("rb") as f:
        while b:=f.read(BUFFER):
            h.update(b);total+=len(b);pace(start,total)
    return h.hexdigest()

def git(*args,raw=False,env=None):
    return sp.check_output(["git","-C",str(REPO),*args],text=not raw,env=env)

def regular(root,path,*,present=True):
    if path.absolute()!=path or not path.is_relative_to(root) or path.resolve()!=path:
        raise RuntimeError("Redirected/escaped studio input: "+str(path))
    for q in (path,*path.parents):
        if q==root.parent:break
        if q.exists():
            st=q.lstat()
            if q.is_symlink() or getattr(st,"st_file_attributes",0)&getattr(stat,"FILE_ATTRIBUTE_REPARSE_POINT",0x400):
                raise RuntimeError("Reparse input refused: "+str(q))
    if present and not path.is_file():raise RuntimeError("Missing studio input: "+str(path))
    return path

def native_source_paths(commit):
    """Clone source/config/shaders plus exact recursive tracked external headers."""
    return StudioSourceClosure.plan(REPO,commit)["source_paths"]

def source_include_identity(commit,work):
    """Separate exact include closure seal, checked even for legacy receipts."""
    return StudioSourceClosure.verify_external(REPO,commit,work,regular)

def source_identity(commit,work):
    """Hash the actual native input tree against Git blob identities."""
    rows=git("ls-tree","-r","-z",commit,"--","Source","Config","Shaders",raw=True).split(b"\0")
    expected={}
    for row in rows:
        if not row:continue
        info,name=row.split(b"\t",1);mode,kind,blob=info.split()
        key=name.decode("utf8")
        if mode not in (b"100644",b"100755") or kind!=b"blob":raise RuntimeError("Nonregular source input")
        if key=="Config/DefaultEngine.ini":continue # intentional private renderer admission, separate exact hash
        target=regular(work,work.joinpath(*PurePosixPath(key).parts))
        data=target.read_bytes()
        h=hashlib.sha1(f"blob {len(data)}\0".encode()+data).hexdigest()
        if h!=blob.decode("ascii"):raise RuntimeError("Native source input differs from Git: "+key)
        expected[key]=h
    allowed=set(expected)|{"Config/DefaultEngine.ini"}
    for folder in ("Source","Config","Shaders"):
        for path in (work/folder).rglob("*"):
            if path.is_file() and path.relative_to(work).as_posix() not in allowed:
                raise RuntimeError("Untracked native source input: "+str(path))
    if not expected:raise RuntimeError("Empty Studio source tree")
    # Keep historical source_tree_sha256 stable; external native inputs have
    # their own seal and are mandatory before any existing driver compile.
    source_include_identity(commit,work)
    return hashlib.sha256(json.dumps(expected,sort_keys=True,separators=(",",":")).encode()).hexdigest()

def local_lfs(commit):
    media=next((Path(x.split("=",1)[1]) for x in git("lfs","env").splitlines() if x.startswith("LocalMediaDir=")),None)
    if media is None or media.drive.casefold()!="d:":raise RuntimeError("D-only local LFS media required")
    objects=[]
    for row in git("lfs","ls-files","-l",commit).splitlines():
        digest,_,name=row.split(" ",2)
        if not re.fullmatch("[0-9a-f]{64}",digest):raise ValueError("Invalid LFS digest")
        path=PurePosixPath(name)
        if path.is_absolute() or ".." in path.parts or path.parts[0]!="Content":raise RuntimeError("Unexpected LFS path")
        obj=regular(media,media/digest[:2]/digest[2:4]/digest)
        if sha(obj)!=digest:raise RuntimeError("Local LFS corrupt or incomplete: "+name)
        objects.append((path,obj,digest,obj.stat().st_size))
    if not objects:raise RuntimeError("Expected local LFS content not present")
    return objects

def private_ticket():
    # Re-use the actual approved source manifest, with the same exact trial
    # flags, not an arbitrary filesystem walk or a new downloaded asset set.
    req=json.loads((ROOT/"Evidence"/"333-request.json").read_text(encoding="utf8"))
    expected=req["lantern_private"]
    env={"UNWRITTEN_LANTERN_PRIVATE":"1","UNWRITTEN_LANTERN_STAGE":str(STAGE),
         "UNWRITTEN_LANTERN_ASPEN_TRIAL":"1","UNWRITTEN_LANTERN_UPLAND_TRIAL":"1",
         "UNWRITTEN_LANTERN_LIVING_GROUND_TRIAL":"1"}
    ticket=LP.requested(ROOT,env)
    if ticket!=expected:raise RuntimeError("Reviewed private stage differs from actual 333 admission")
    receipt=regular(STAGE,STAGE/"Saved/LanternPrivate/receipt.json")
    rows=LivingGroundAdmission.augment(STAGE,LP.manifest(receipt),sha(receipt),ticket["living_ground_trial"])
    LP.verify_aspen_ticket(ticket,rows)
    if len(rows)!=ticket["files"] or sum(r["bytes"] for r in rows)!=ticket["bytes"]:raise RuntimeError("Private closure mismatch")
    for row in rows:
        src=regular(STAGE,STAGE.joinpath(*LP.entry_name(row["package"]).parts))
        # Exact bytes are hashed on the exclusive destination immediately
        # after copying, so a changed source cannot be admitted. Avoid a
        # second full 6.6GB read before the same cryptographic check.
        if src.stat().st_size!=row["bytes"]:raise RuntimeError("Private asset size differs: "+row["package"])
    return ticket,rows

def copy_exact(src,target,digest,bytes_,root):
    regular(root,target,present=False)
    if target.exists():raise RuntimeError("Fresh destination required: "+str(target))
    target.parent.mkdir(parents=True,exist_ok=True)
    start=time.monotonic();total=0
    with src.open("rb") as f,target.open("xb") as out:
        while b:=f.read(BUFFER):
            out.write(b);total+=len(b);pace(start,total)
    if target.stat().st_size!=bytes_ or sha(target)!=digest:raise RuntimeError("Copied content mismatch: "+str(target))

def prepare(commit):
    if os.name!="nt" or ROOT.drive.casefold()!="d:" or ROOT.resolve()!=ROOT:
        raise RuntimeError("D-only canonical Studio root required")
    if not re.fullmatch("[0-9a-f]{40}",commit) or git("rev-parse","HEAD").strip()!=commit or git("status","--porcelain"):
        raise RuntimeError("Exact clean Studio source revision required")
    if (ROOT/"gaming-mode.gate").exists():raise RuntimeError("Owner gaming hold; defer copy")
    # This copy never writes an active/pending/native snapshot. An explicitly
    # coordinated separate copy may overlap the current native worker.
    active=(json.loads((ROOT/"active.json").read_text(encoding="utf8")) if (ROOT/"active.json").exists() else None)
    if PROJECT_ROOT.exists():
        regular(ROOT,PROJECT_ROOT,present=False)
    else:PROJECT_ROOT.mkdir()
    target=PROJECT_ROOT/commit[:12]
    if target.exists():raise RuntimeError("Exact copy already reserved; preserve it")
    print("Verifying local Git LFS object closure",flush=True)
    objects=local_lfs(commit);print("Verifying exact private stage closure",flush=True);ticket,rows=private_ticket()
    # Explicit upper d reserve bound: assets + tracked data + verified native
    # qualification space. No existing project or intermediate is copied.
    tracked_bytes=sum(int(l.split(None,4)[3]) for l in git("ls-tree","-rl",commit).splitlines() if len(l.split(None,4))==5 and l.split(None,4)[3].isdigit())
    projected=tracked_bytes+sum(o[3] for o in objects)+ticket["bytes"]+5*1024**3
    if shutil.disk_usage(ROOT).free<FLOOR+projected:raise RuntimeError("Studio copy would breach D: reserve")
    target.mkdir();work=target/"Project";work.mkdir()
    print("Fresh isolated Studio copy reserved",target,flush=True)
    index=target/"snapshot.index"
    env=dict(os.environ,GIT_INDEX_FILE=str(index),GIT_LFS_SKIP_SMUDGE="1",GIT_TERMINAL_PROMPT="0")
    sp.run(["git","-C",str(REPO),"read-tree",commit],env=env,check=True)
    # Reject symlinks and submodules; only checked-in files are copied.
    entries=git("ls-files","--stage","-z",raw=True,env=env).split(b"\0")
    for ent in entries:
        if not ent:continue
        info,name=ent.split(b"\t",1);mode,_,stage=info.split(b" ")
        rel=PurePosixPath(name.decode("utf8"))
        if mode not in (b"100644",b"100755") or stage!=b"0" or rel.is_absolute() or ".." in rel.parts or ".git" in rel.parts:raise RuntimeError("Unexpected tracked Studio input")
    sp.run(["git","-C",str(REPO),"checkout-index","-af","--ignore-skip-worktree-bits","--prefix="+work.as_posix()+"/"],env=env,check=True)
    print("Tracked tree copied; hydrating local verified source assets",flush=True)
    for path,obj,digest,n in objects:
        dst=regular(work,work.joinpath(*path.parts))
        if dst.stat().st_size>2048:raise RuntimeError("Unexpected non-pointer checkout: "+str(path))
        pointer=dst.read_bytes()
        expected=(f"oid sha256:{digest}\n").encode()
        if len(pointer)>2048 or expected not in pointer.replace(b"\r\n",b"\n") or b"version https://git-lfs.github.com/spec/v1" not in pointer:raise RuntimeError("Expected exact local LFS pointer: "+str(path))
        part=dst.with_name(dst.name+".studio-lfs-part")
        copy_exact(obj,part,digest,n,work);os.replace(part,dst)
    LocalOutfit.install(OUTFIT,work)
    print("Copying exact licensed manifest into Studio only",flush=True)
    for row in rows:
        src=regular(STAGE,STAGE.joinpath(*LP.entry_name(row["package"]).parts))
        dst=work.joinpath(*LP.entry_name(row["package"]).parts)
        copy_exact(src,dst,row["sha256"],row["bytes"],work)
    if not (work/"UnwrittenLands.uproject").is_file() or not (work/"Source").is_dir() or (work/".git").exists() or (work/"Saved").exists() or (work/"Intermediate").exists():
        raise RuntimeError("Project closure or isolation mismatch")
    # This existing setup script only copies exact installed UE template
    # assets. No editor, shader, native compile or package is started.
    sp.run(["pwsh.exe","-NoProfile","-File",str(work/"Tools/Setup.ps1")],check=True)
    LP.configure_renderer({"lantern_private":ticket},work)
    descriptor=work/"UnwrittenLands.uproject"
    data=json.loads(descriptor.read_text(encoding="utf8"))
    data["Description"]="Wildwood Studio | Independent Unwritten Lands forest project"
    descriptor.write_text(json.dumps(data,indent=2)+"\n",encoding="utf8")
    record={"source":commit,"project":str(work),"lfs_objects":len(objects),"private_ticket":ticket,
            "profile":str(ROOT/"StudioPlayerProfile"),"saved_journey_authority":False,
            "editor_launched":False,"package_built":False,
            "source_tree_sha256":source_identity(commit,work),
        "source_include_closure":source_include_identity(commit,work),
            "project_sha256":sha(work/"UnwrittenLands.uproject"),"private_renderer_sha256":sha(work/"Config/DefaultEngine.ini"),
            "concurrent_native_at_admission":active.get("id") if active else None}
    with (target/"studio-copy.json").open("x",encoding="utf8") as f:json.dump(record,f,indent=2,sort_keys=True)
    return record

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--prepare",action="store_true",required=True)
    p.add_argument("--sha",required=True)
    p.add_argument("--owner-isolated-copy-reviewed",action="store_true",required=True)
    a=p.parse_args()
    # Separate copy lock: no native work is started, no active source is
    # changed; the canonical worker keeps its own independent exclusive lock.
    os.environ["UNWRITTEN_D_BUILD"]="1"
    import Package
    with Package.lock("studio-copy"):
        print(json.dumps(prepare(a.sha),indent=2))
if __name__=="__main__":main()

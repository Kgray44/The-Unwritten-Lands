"""Standing, operator-approved auto-admission for ordinary Foundry submissions.

This reviews exact local Git source metadata only. It never executes submitted
commands, opens Unreal, publishes, merges, transfers assets, or broadens the
existing routine registry. Unrecognized/changed/unsafe submissions stay manual.
"""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import time
import subprocess as sp

import Foundry as F
import FoundrySchedulerState as S

# Deliberately narrow: no shared root, build infrastructure, executable
# helper scripts, plugin/config changes, binary assets or shared registries.
SOURCE_ROOT="Source/UnwrittenLands/"
DOC_ROOT="docs/"
SHARED={"ui","wildwoodstudio","compassnative","foundry","core","shared",
        "registry","registries","horizon","save","saves","worldauthority",
        "radiance","atmosphere","runningbuild","keystone","system","systems"}
SOURCE_EXT={".cpp",".h",".hpp"}
ALLOWED_ORIGINS={"https://github.com/Kgray44/The-Unwritten-Lands","git@github.com:Kgray44/The-Unwritten-Lands"}
MAX_SCAN=32
MAX_TEXT=16<<20

def policy_file(root):return S.directory(root)/"AutoPolicy.json"
def policies(root):return S.load(policy_file(root),dict(version=1,generation=0,policies={}))
def review_path(root,key):
    S.require(S.ID.fullmatch(key),"Invalid submission ID")
    return S.directory(root)/"AutoReviews"/(key+".json")
def origin(source):
    value=F.git("remote","get-url","origin",cwd=source).removesuffix(".git")
    S.require(value in ALLOWED_ORIGINS,"Untrusted checkout origin")
    return value

def regular_checkout(source):
    S.require(source.is_absolute() and source.resolve()==source and source.is_dir() and not source.is_symlink(),"Untrusted or redirected checkout")
    S.require(Path(F.git("rev-parse","--show-toplevel",cwd=source)).resolve()==source,"Exact repository root required")
    return source

def prefix_valid(p):
    S.require(isinstance(p,str) and p.endswith("/") and "\\" not in p and ":" not in p and not p.startswith("/") and ".." not in PurePosixPath(p).parts and "//" not in p,"Invalid allowed prefix")
    parts=PurePosixPath(p).parts
    if p.startswith(SOURCE_ROOT):
        S.require(len(parts)>=3 and parts[2].casefold() not in SHARED,"Shared or broad source prefix requires manual review")
    elif p.startswith(DOC_ROOT):
        S.require(len(parts)>=2 and parts[1].casefold() not in {"foundry","systems","shared","registry","integration","superpowers"} and (parts[1].casefold()!="returns" or len(parts)>=3),"Shared or broad documentation prefix requires manual review")
    else:raise ValueError("Only explicit domain source/docs prefixes can auto-admit")
    return p

def valid_policy(p,root,check_checkout=False):
    S.require(set(p)=={"id","routine","source_root","origin","project","allowed_prefixes","enabled"},"Exact standing policy schema; no arbitrary commands")
    S.require(S.ROUTINE.fullmatch(p["id"]) and S.ROUTINE.fullmatch(p["routine"]) and isinstance(p["project"],str) and 0<len(p["project"])<=100 and type(p["enabled"]) is bool,"Invalid policy identity")
    S.require(p["origin"] in ALLOWED_ORIGINS,"Exact approved GitHub origin required")
    source=Path(p["source_root"]);S.require(source.is_absolute() and source.resolve()==source,"Exact canonical checkout root")
    # Production never installs trust for checkouts outside the local coordination host.
    if Path(root)==F.ROOT:S.require(source.drive.upper()==F.ROOT.drive.upper() and source.is_relative_to(F.ROOT.parent.parent),"Approved checkout on the queue volume required")
    S.require(type(p["allowed_prefixes"]) is list and 1<=len(p["allowed_prefixes"])<=12 and len(set(p["allowed_prefixes"]))==len(p["allowed_prefixes"]),"Exact bounded domain prefixes")
    for pref in p["allowed_prefixes"]:prefix_valid(pref)
    routines=S.registry(root)["routines"]
    S.require(p["routine"] in routines,"Install trusted routine first")
    S.require("kind" not in routines[p["routine"]],"Specialist exact source requires explicit admission; no standing executable grant")
    if check_checkout:S.require(origin(regular_checkout(source))==p["origin"],"Configured checkout origin differs")
    return p

def configure(root,p,expected_generation):
    p=valid_policy(dict(p),root,check_checkout=True);p["source_root"]=str(Path(p["source_root"]))
    with S.mutex(root):
        import FoundryExactAdmission as E
        S.require(not E.current(root),"Exact policy armed")
        q=policies(root);S.require(q["version"]==1 and q["generation"]==expected_generation,"Stale standing policy generation")
        old=q["policies"].get(p["id"])
        if old:S.require({k:v for k,v in old.items() if k!="enabled"}=={k:v for k,v in p.items() if k!="enabled"},"New policy identity required for changed standing scope")
        q["policies"][p["id"]]=p;q["generation"]+=1;S.atomic(policy_file(root),q);return q

def allowed_file(f,policy):
    S.require(isinstance(f,str) and not f.startswith("/") and "\\" not in f and ":" not in f and ".." not in PurePosixPath(f).parts and "." not in PurePosixPath(f).parts and "//" not in f and not any(ord(c)<32 for c in f),"Unsafe source path")
    S.require(any(f.startswith(p) for p in policy["allowed_prefixes"]),"File outside standing domain scope: "+f)
    parts=PurePosixPath(f).parts;ext=PurePosixPath(f).suffix.casefold()
    if f.startswith(SOURCE_ROOT):
        S.require(len(parts)>=4 and parts[2].casefold() not in SHARED and ext in SOURCE_EXT,"Build/shared/executable infrastructure requires manual review")
        S.require(not any(x.casefold() in {"registry","registries","build","tools","config","plugins","shared"} for x in parts[2:-1]),"Nested shared/build infrastructure requires manual review")
        S.require(not PurePosixPath(f).name.casefold().endswith((".build.cs",".target.cs")) and "registry" not in PurePosixPath(f).stem.casefold(),"Build or registry input requires manual review")
    else:S.require(f.startswith(DOC_ROOT) and ext==".md","Only scoped documentation is automatic")
    return True

def exact_source(root,r,policy,routine):
    source=regular_checkout(Path(policy["source_root"]))
    S.require(Path(r["source"])==source and origin(source)==policy["origin"],"Untrusted exact checkout or origin")
    S.require(r["project"]==policy["project"],"Different standing project")
    S.validate_pending(r,routine)
    # Use Git objects and a real current clean checkout; no network or
    # executable submitted command is invoked.
    S.require(F.git("rev-parse","HEAD",cwd=source)==r["commit"],"Current checkout HEAD differs; new submission or Core review")
    S.require(not F.git("status","--porcelain",cwd=source),"Dirty checkout requires manual review")
    S.require(F.git("rev-parse","--verify",r["base"]+"^{commit}",cwd=source)==r["base"],"Unknown exact base")
    S.require(F.git("rev-parse","--verify",r["commit"]+"^{commit}",cwd=source)==r["commit"],"Unknown exact head")
    F.git("merge-base","--is-ancestor",routine["baseline"],r["base"],cwd=source)
    if r["base"]!=routine["baseline"]:
        deps=[S.load(S.grant_path(root,k)) for k in r["depends"]]
        S.require(any(x and x["commit"]==r["base"] and x["routine"]==routine["id"] and x["claim"] is None and x["status"]=="ready" for x in deps),"Nonbaseline base requires same eligible admitted dependency")
    S.require(not F.git("rev-list","--merges",r["base"]+".."+r["commit"],cwd=source),"Merge history requires manual review")
    S.require(1<=int(F.git("rev-list","--count",r["base"]+".."+r["commit"],cwd=source))<=32,"Long source history requires manual review")
    files=F.delta(source,r["base"],r["commit"])
    S.require(files==r["files"],"Submitted delta differs from exact Git source")
    stat=sp.check_output(["git","--no-lazy-fetch","diff","--name-status","--no-renames","-z",r["base"],r["commit"]],cwd=source).decode("utf8").rstrip("\0").split("\0")
    S.require(len(stat)==2*len(files) and stat[1::2]==files and all(x in ("A","M") for x in stat[::2]),"Deletion/rename/type change requires manual review")
    total=0
    for f in files:
        allowed_file(f,policy)
        item=F.git("ls-tree",r["commit"],"--",f,cwd=source)
        meta,sep,name=item.partition("\t")
        S.require(sep and name==f,"Exact source blob missing")
        mode,kind,oid=meta.split()
        S.require(mode=="100644" and kind=="blob","Executable link or unsupported source type requires manual review")
        total+=int(F.git("cat-file","-s",oid,cwd=source))
        S.require(total<=MAX_TEXT,"Large source delta requires explicit manual review")
        # Bounded source bytes only, not licensed assets or large binaries.
        raw=sp.check_output(["git","--no-lazy-fetch","cat-file","blob",oid],cwd=source)
        S.require(b"\0" not in raw and not raw.startswith(b"version https://git-lfs"),"Binary/LFS content requires manual review")
        raw.decode("utf8")
    return files

def auto_grant(root,key,row,digest,p,policy_generation,at):
    """Atomically recheck policy/control/pending snapshot before granting."""
    with S.mutex(root):
        import FoundryExactAdmission as E
        S.require(not E.current(root) and not E.marker(root,key).exists(),"Exact admission reserved")
        control=S.read_control(root);q=policies(root)
        S.require(control["mode"]=="auto" and not(Path(root).parent.parent/"gaming-mode.gate").exists(),"Auto-admission paused/gaming")
        S.require(q["generation"]==policy_generation and q["policies"].get(p["id"])==p and p["enabled"],"Standing policy changed during review")
        routine=S.registry(root)["routines"].get(p["routine"])
        S.require(routine is not None,"Routine removed")
        actual,sha=S.pending(root,key);S.validate_pending(actual,routine)
        S.require(sha==digest and actual==row,"Pending bytes changed during standing review")
        # Recheck current clean HEAD at the final grant boundary, never use
        # mutable worktree bytes to integrate afterward.
        source=regular_checkout(Path(p["source_root"]))
        S.require(origin(source)==p["origin"],"Trusted checkout origin changed during grant")
        S.require(F.git("rev-parse","HEAD",cwd=source)==row["commit"],"Current checkout HEAD changed during review")
        S.require(not F.git("status","--porcelain",cwd=source),"Dirty checkout during grant")
        gp=S.grant_path(root,key)
        if gp.exists():return None
        S.require(not any(key in c["ids"] for c in S.records(root,"Claims").values()),"Already claimed")
        # HEAD/dirty can change after this grant but the immutable commit and
        # record digest still govern freeze. No worktree bytes are integrated.
        g=dict(version=1,id=key,commit=row["commit"],routine=p["routine"],record_sha256=digest,priority=0,queued_at=at,
               revision=1,status="ready",claim=None,admitted_by="standing_policy",policy_id=p["id"],policy_generation=policy_generation)
        S.atomic(gp,g);return g

def review(root,key,digest,generation,status,reason,at,old=None):
    with S.mutex(root):
        previous=S.load(review_path(root,key))
        # A submission ID may never silently become a different record.
        if previous and previous["record_sha256"]!=digest:
            status="manual_hold";reason="Pending bytes changed after initial standing review; resubmit a new ID";digest=previous["record_sha256"]
        attempts=(old.get("attempts",0)+1) if old else 1
        nxt=at+min(600,30*(2**min(5,attempts-1))) if status=="deferred" else 0
        r=dict(version=1,id=key,record_sha256=digest,policy_generation=generation,status=status,reason=str(reason)[:512],at=at,attempts=attempts,not_before=nxt)
        S.atomic(review_path(root,key),r);return r

def scan(root,at=None):
    """Bounded work only for new Pending inputs or a changed policy/hold."""
    root=Path(root);at=time.time() if at is None else at
    if S.read_control(root)["mode"]!="auto" or (root.parent.parent/"gaming-mode.gate").exists():return []
    import FoundryExactAdmission as E
    if E.current(root):return []
    cfg=policies(root);active=[p for p in cfg["policies"].values() if p["enabled"]]
    if not active:return []
    grants=S.records(root,"Grants");prior=S.records(root,"AutoReviews");done=[];count=0
    for path in sorted((root/"Pending").glob("*.json")):
        key=path.stem
        if key in grants or not S.ID.fullmatch(key):continue
        if count>=MAX_SCAN or S.read_control(root)["mode"]!="auto" or (root.parent.parent/"gaming-mode.gate").exists():break
        try:r,digest=S.pending(root,key)
        except (ValueError,KeyError,TypeError,OSError) as ex:
            old=prior.get(key)
            if not old:
                digest="unavailable"
                try:
                    if path.is_file() and not path.is_symlink() and path.resolve()==path.absolute() and path.stat().st_size<=S.MAX_RECORD:
                        digest=hashlib.sha256(path.read_bytes()).hexdigest()
                except OSError:pass
                review(root,key,digest,cfg["generation"],"manual_hold","Invalid pending submission: "+str(ex),at)
            continue
        old=prior.get(key)
        if old and old["record_sha256"]!=digest:
            if old.get("reason")!="Pending bytes changed after initial standing review; resubmit a new ID":review(root,key,digest,cfg["generation"],"manual_hold","Pending bytes changed",at,old)
            continue
        if old and old["policy_generation"]==cfg["generation"] and (old["status"]=="manual_hold" or old["not_before"]>at):continue
        count+=1
        matches=[p for p in active if isinstance(r.get("source"),str) and Path(p["source_root"])==Path(r["source"]) and p["project"]==r.get("project")]
        if len(matches)!=1:
            review(root,key,digest,cfg["generation"],"manual_hold","Unknown or ambiguous standing checkout/project",at,old);continue
        p=matches[0]
        try:
            valid_policy(p,root);routine=S.registry(root)["routines"].get(p["routine"])
            S.require(routine and routine["enabled"],"Trusted routine disabled")
            exact_source(root,r,p,routine)
            g=auto_grant(root,key,r,digest,p,cfg["generation"],at)
            if g:done.append(g)
        except (ValueError,KeyError,TypeError,OSError,sp.CalledProcessError,UnicodeError) as ex:
            # Only transient clean/current/dependency gates retry, with
            # bounded backoff; unsafe paths, metadata and origin stay manual.
            message=str(ex);transient=any(x in message for x in ("Dirty checkout","Current checkout HEAD","same eligible admitted dependency","Trusted routine disabled","Auto-admission paused"))
            review(root,key,digest,cfg["generation"],"deferred" if transient else "manual_hold",message,at,old)
    return done

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--root",type=Path,default=F.ROOT)
    sub=p.add_subparsers(dest="action",required=True);sub.add_parser("status")
    c=sub.add_parser("configure");c.add_argument("policy",type=Path);c.add_argument("--generation",type=int,required=True);c.add_argument("--apply",action="store_true")
    a=p.parse_args()
    if a.action=="status":print(json.dumps(dict(policies=policies(a.root),reviews=S.records(a.root,"AutoReviews")),indent=2));return
    S.require(a.apply,"Explicit Core standing policy authorization (--apply) required")
    raw=a.policy.read_bytes();S.require(len(raw)<=S.MAX_RECORD,"Oversize policy")
    print(json.dumps(configure(a.root,json.loads(raw),a.generation),indent=2))
if __name__=="__main__":main()

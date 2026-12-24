"""Bounded, owner-released author + independent fresh native graph proof.

No build, cook, package, normal release pointer, existing source or save write.
Requires a successful actual Studio route and exact retained runtime copy.
Run only in the global native worker slot; never starts from import.
"""
from __future__ import annotations
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess as sp
import sys

from StudioGroundInputs import ROOT, PLAN, sha, prepare, verify_stage, read

HERE=Path(__file__).resolve().parent
DRIVER_REPO=HERE.parents[2]
MATERIAL_FILES=("StudioGroundMaterial.py","StudioGroundSources.json")
ORIGINAL_AUTHOR="6ced152e5b71881ccf9c5e6ddbb77a8544f52471d176cb37ee8021fe44d8acda"
RETIRED={"result":"b91f8bed734c2cc3f63d183b54e8c4a0b78d58dcfd0903bfedcb72d78ecc04be",
         "log":"7c9c288b715e86c0ff7576c286624174b7fda3289d09737de412873c92d47944",
         "admitted":"a773c2d8ec121e172d28d430609b1d7a98a130b26f0891ffbc4e0d15ccafebd4",
         "release":"3f39fd30d4505e24579976c7a66b10398d86ad7257bcda87451b5d8df3ff946d"}
NEW_PACKAGES={"Content/Foundry/StudioTerrain/M_WildwoodStudioGround.uasset",
              "Content/Foundry/StudioTerrain/MI_WildwoodStudioGround.uasset"}
PASS_STATES={"LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW","LOCAL_EDITOR_COVERAGE_PASS_PENDING_VISUAL_REVIEW"}

def hash_ok(value,n=64):
    return isinstance(value,str) and bool(re.fullmatch(r"[0-9a-f]{"+str(n)+r"}",value))

def exclusive(path,data):
    with path.open("x",encoding="utf8") as f:json.dump(data,f,indent=2);f.flush();os.fsync(f.fileno())

def git(repo,*args):
    return sp.check_output(["git","-C",str(repo),*args],text=True).strip()

def bind_prior(prior,copy,source,copy_hash,dll_hash):
    if (prior.get("status") not in PASS_STATES or prior.get("source")!=source or
        prior.get("project")!=str(copy/"Project") or prior.get("editor_exit")!=0 or prior.get("game_exit")!=0 or
        prior.get("copy_receipt_sha256")!=copy_hash or prior.get("editor_dll_sha256")!=dll_hash or
        prior.get("publication_authority") is not False or prior.get("package_built") is not False or
        not prior.get("images")):
        raise ValueError("No exact successful retired native Studio route")

def content_index(stage):
    # Metadata detects changes outside the explicitly admitted assets, whose
    # full bytes are validated separately. No multi-GB rehash or copy here.
    return {p.relative_to(stage).as_posix():(p.stat().st_size,p.stat().st_mtime_ns)
            for p in (stage/"Content").rglob("*") if p.is_file()}

def unchanged_content(before,after,expected_additions):
    if any(after.get(key)!=row for key,row in before.items()) or set(after)-set(before)!=set(expected_additions):
        raise ValueError("Unexpected content modification/deletion/addition")

def workflow(owner,commit,driver_commit,copy,prior_path,attempt,retry_constructor=False):
    if not all(hash_ok(c,40) for c in (commit,driver_commit)):raise ValueError("Exact source commits required")
    for repo,head in ((owner,commit),(DRIVER_REPO,driver_commit)):
        if repo.drive.casefold()!="d:" or repo.resolve()!=repo or git(repo,"rev-parse","HEAD")!=head or git(repo,"status","--porcelain"):
            raise ValueError("Exact clean D source checkout required")
    # Material graph and plan must be identical to the current owner branch;
    # the extra workflow and strict stage guard are owned by this driver.
    owner_tools=owner/"Tools/Verdant/Studio"
    if any(sha(owner_tools/name)!=sha(HERE/name) for name in MATERIAL_FILES):
        raise ValueError("Current owner material plan differs; integrate/review instead of guessing")
    if sha(owner_tools/"AuthorStudioGround.py")!=ORIGINAL_AUTHOR:
        raise ValueError("Owner original author differs from reviewed exact constructor repair baseline")
    if copy.parent!=ROOT/"WildwoodStudioRuntime" or copy.resolve()!=copy or not hash_ok(copy.name,12):
        raise ValueError("Exact nested runtime copy required")
    if prior_path.parent!=ROOT/"Evidence" or prior_path.resolve()!=prior_path:
        raise ValueError("Exact prior native receipt required")
    sys.path.insert(0,str(owner/"Tools"))
    from StudioProject import regular,source_identity
    from StudioNative import monitored,foreign_native
    os.environ["UNWRITTEN_D_BUILD"]="1"
    import Package as P
    work=copy/"Project"
    receipt=regular(copy,copy/"studio-copy.json");rec=read(receipt)
    prior_path=regular(ROOT,prior_path);prior=read(prior_path)
    receipt_hash=sha(receipt);prior_hash=sha(prior_path)
    dll=regular(work,work/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll");dll_hash=sha(dll)
    bind_prior(prior,copy,commit,receipt_hash,dll_hash)
    if (rec.get("source")!=commit or rec.get("project")!=str(work) or rec.get("package_built") is not False or
        rec.get("saved_journey_authority") is not False):
        raise ValueError("Copy receipt mismatch")
    for rel,field in (("UnwrittenLands.uproject","project_sha256"),("Config/DefaultEngine.ini","private_renderer_sha256")):
        if sha(regular(work,work/rel))!=rec[field]:raise ValueError("Exact copy descriptor/renderer changed")
    evidence=ROOT/"Evidence"
    prefix=f"studio-ground-{commit[:8]}-{attempt}"
    result=evidence/(prefix+"-result.json")
    ticket=copy/"studio-ground-owner-release.json"
    proof=work/"Saved/StudioGroundSource"
    logs={phase:(evidence/(prefix+f"-{phase}.log"),evidence/(prefix+f"-{phase}.process.log")) for phase in ("author","fresh")}
    if any(p.exists() for p in (result,*[p for pair in logs.values() for p in pair],*[work/p for p in NEW_PACKAGES],proof/"author.json",proof/"fresh.json")):
        raise ValueError("Fresh attempt only; preserve partial prior native author evidence")
    old={ "result":evidence/"studio-ground-b72fcc54-layered-01-result.json",
          "log":evidence/"studio-ground-b72fcc54-layered-01-author.log",
          "admitted":proof/"admitted.json","release":ticket}
    retry_ticket=copy/("studio-ground-owner-release-"+attempt+".json")
    if retry_constructor:
        if commit!="b72fcc5495ed396ba2b66d53f494105a85ee4796" or any(not p.is_file() or sha(p)!=RETIRED[k] for k,p in old.items()) or retry_ticket.exists():
            raise ValueError("Exact retired constructor failure/admission required")
        retired=read(old["result"])
        if retired.get("status")!="FAIL" or retired.get("author_exit")!=4294967295 or retired.get("copy_receipt_sha256")!=receipt_hash:
            raise ValueError("Not actual original author failure")
        if "assert len(lib.get_material_expression_input_names(custom))==23" not in old["log"].read_text(errors="replace"):
            raise ValueError("Original constructor input failure not witnessed")
    elif ticket.exists() or proof.exists():
        raise ValueError("Previous stage receipt requires reviewed exact recovery")
    def idle():
        if P.playing() or foreign_native():raise RuntimeError("Owner/native process active")
        if P.ACTIVE.exists() or P.PENDING.exists():raise RuntimeError("Canonical worker receipt active")
    P.player_window=idle
    out={"status":"BLOCKED","source":commit,"driver_source":driver_commit,"project":str(work),
         "copy_receipt_sha256":receipt_hash,"prior_receipt":str(prior_path),"prior_receipt_sha256":prior_hash,
         "editor_dll_sha256":dll_hash,"source_plan_sha256":sha(PLAN),"publication_authority":False,
         "package_built":False,"release_eligible":False,"rendered_gameplay":False}
    with P.lock("worker"):
        idle();P.preflight()
        if source_identity(commit,work)!=rec["source_tree_sha256"]:raise ValueError("Native owner source changed")
        exclusive(result,out)
        try:
            before=content_index(work)
            plan=read(PLAN)
            missing=[row for row in plan["files"] if row["package"] not in before]
            if shutil.disk_usage(work).free-sum(row["bytes"] for row in missing)<30*1024**3:
                raise RuntimeError("Insufficient D space above approved floor")
            release={"status":"EXACT_NATIVE_OWNER_RELEASE","source":commit,"copy_receipt_sha256":receipt_hash,
                     "prior_receipt":str(prior_path),"prior_receipt_sha256":prior_hash,"driver_source":driver_commit,
                     "publication_authority":False,"allowed_additions":sorted(NEW_PACKAGES|{row["package"] for row in missing})}
            idle()
            if retry_constructor:
                if missing or any(sha(p)!=RETIRED[k] for k,p in old.items()):
                    raise RuntimeError("Prior exact stage changed; no new input copy permitted")
                exclusive(retry_ticket,dict(release,retired_receipts=RETIRED,original_release_sha256=sha(ticket)))
                inputs=verify_stage(work)
                out.update(recovery_release_sha256=sha(retry_ticket),retired_receipts=RETIRED)
            else:
                exclusive(ticket,release)
                inputs=prepare(work)
            out.update(status="RUNNING",owner_release_sha256=sha(ticket),missing_source_packages=len(missing),
                       missing_source_bytes=sum(row["bytes"] for row in missing));P.write(result,out)
            staged=content_index(work)
            unchanged_content(before,staged,{row["package"] for row in missing})
            def preserve():
                if sha(receipt)!=receipt_hash or sha(prior_path)!=prior_hash or sha(dll)!=dll_hash or verify_stage(work)!=inputs:
                    raise RuntimeError("Owner receipt, native artifact or exact inputs changed")
                if retry_constructor and any(sha(p)!=RETIRED[k] for k,p in old.items()):
                    raise RuntimeError("Retired original author/admission evidence changed")
            preserve()
            for phase,script,marker,expected_status in (
                ("author","AuthorStudioGround.py","STUDIO_GROUND_AUTHOR COMPLETE","AUTHORED_PENDING_FRESH_NATIVE"),
                ("fresh","VerifyStudioGround.py","STUDIO_GROUND_FRESH VERIFIED","FRESH_NATIVE_GRAPH_VERIFIED_PENDING_RENDER")):
                idle();P.preflight()
                log,process=logs[phase]
                ec,seconds=monitored(P,[P.UE/"Engine/Binaries/Win64/UnrealEditor-Cmd.exe",work/"UnwrittenLands.uproject",
                    "-run=pythonscript",f"-script={HERE/script}","-AllowCommandletRendering","-d3d12",
                    "-unattended","-nop4","-nosplash",f"-abslog={log}"],process,900)
                out[phase+"_exit"]=ec;out[phase+"_seconds"]=seconds;P.write(result,out)
                if ec!=0 or not log.is_file() or marker not in log.read_text(errors="replace"):
                    raise RuntimeError("Actual "+phase+" UE commandlet failed or lacked terminal marker")
                row=read(proof/(phase+".json"))
                if row.get("status")!=expected_status or row.get("native_compile_errors")!=[] or row.get("release_eligible") is not False:
                    raise RuntimeError("Actual "+phase+" evidence missing")
                out[phase+"_receipt_sha256"]=sha(proof/(phase+".json"));P.write(result,out)
                unchanged_content(staged,content_index(work),NEW_PACKAGES);preserve()
            author,fresh=read(proof/"author.json"),read(proof/"fresh.json")
            if fresh.get("author_sha256")!=sha(proof/"author.json") or author.get("texture_count")!=15 or fresh.get("texture_count")!=15 or len(fresh.get("native_texture_dimensions",{}))!=15:
                raise RuntimeError("Fresh native dependency proof incomplete")
            out.update(status="FRESH_NATIVE_GRAPH_VERIFIED_PENDING_RENDER",authored_packages=author["files"],
                       runtime_trial_flag="-WildwoodStudioGroundTrial",native_dependency_count=15,
                       render_required=True,unchanged_existing_content_metadata=True,exact_private_inputs_unchanged=True)
            P.write(result,out)
        except BaseException as exc:
            out.update(status="FAIL",error=str(exc));P.write(result,out);raise
    return out

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--owner-checkout",required=True,type=Path);p.add_argument("--owner-source",required=True)
    p.add_argument("--driver-source",required=True);p.add_argument("--copy-root",required=True,type=Path)
    p.add_argument("--prior-receipt",required=True,type=Path);p.add_argument("--attempt",required=True)
    p.add_argument("--owner-native-slot-reviewed",action="store_true",required=True)
    p.add_argument("--retry-author-constructor-blank",action="store_true")
    a=p.parse_args()
    if not re.fullmatch(r"[a-z0-9-]{1,24}",a.attempt):raise ValueError("Fresh bounded attempt ID required")
    print(json.dumps(workflow(a.owner_checkout,a.owner_source,a.driver_source,a.copy_root,a.prior_receipt,a.attempt,a.retry_author_constructor_blank),indent=2))
if __name__=="__main__":main()

"""Host-local Foundry automation. Explicitly start on the trusted Core host.

The scheduler never owns the Unreal heavy lock and never publishes. Each
fixed native stage goes through the existing FoundryBatch/FoundryNative lease.
A crash without a durable exit receipt is an uncertainty HOLD, not a retry.
"""
import argparse
import hashlib
import json
import math
import re
import os
from pathlib import Path
import subprocess
import sys
import time
import uuid

import FoundrySchedulerState as S

from Foundry import ROOT
HERE=Path(__file__).resolve().parents[1]
TERMINAL={"completed","failed","held","recovery_hold"}
ACTIVE={"ready","running","deferred"}
STAGES=("freeze","prepare","build","test")
MAX_YIELDS=6
MAX_STAGE_RUNS=12

def now():return time.time()

def identity(pid):
    import psutil
    return dict(pid=pid,started=psutil.Process(pid).create_time())

def alive(record):
    """True for exact identity; unknown permissions are conservatively live."""
    if not record:return False
    import psutil
    try:
        p=psutil.Process(record["pid"])
        return p.create_time()==record["started"] and p.is_running()
    except psutil.NoSuchProcess:return False
    except (psutil.AccessDenied,OSError):return True

def digest(path):
    with path.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()

def plan_candidates(root,at=None,target=None):
    """Metadata eligibility only; actual freeze still validates every Git delta."""
    at=now() if at is None else at
    reg=S.registry(root)["routines"];grants=S.records(root,"Grants")
    claimed={k for c in S.records(root,"Claims").values() for k in c["ids"]}
    ready={};reasons={}
    for key,g in grants.items():
        if g["status"]!="ready" or g["claim"] or key in claimed:
            reasons[key]="already claimed" if g["claim"] or key in claimed else g["status"];continue
        try:
            S.require(S.grant_policy_enabled(root,g),"Standing policy disabled or absent; unused grant excluded")
            r,h=S.pending(root,key);routine=reg.get(g["routine"])
            S.require(routine is not None,"trusted routine absent")
            S.require(r["commit"]==g["commit"] and h==g["record_sha256"],"reviewed pending bytes changed")
            S.validate_pending(r,routine)
            ready[key]=(g,r,routine)
        except (ValueError,KeyError,TypeError,OSError) as e:reasons[key]=str(e)
    # Stable aging: each priority level is five minutes, older low-priority
    # work cannot be starved forever by a stream of high-priority arrivals.
    rank=lambda k:(ready[k][0]["queued_at"]-300*ready[k][0]["priority"],ready[k][0]["queued_at"],k)
    order=sorted(ready,key=rank)
    def closure(key,stack,done):
        if key in done:return []
        if key in stack:raise ValueError("dependency cycle")
        if key not in ready:raise ValueError("dependency unavailable: "+key)
        stack=stack|{key};result=[]
        for d in ready[key][1]["depends"]:
            if d not in ready:raise ValueError("dependency not in eligible same batch: "+d)
            if ready[d][0]["routine"]!=ready[key][0]["routine"]:raise ValueError("dependency has incompatible routine")
            result+=closure(d,stack,done|set(result))
        return result+[key]
    if target is not None:
        if target not in ready:return [],reasons
        order=[target]+[k for k in order if k!=target]
    picked=[];routine_id=None
    for k in order:
        if k in picked:continue
        g,r,routine=ready[k]
        if routine_id is not None and g["routine"]!=routine_id:continue
        try:
            add=closure(k,set(),set(picked))
            S.require(len(picked)+len(add)<=routine["max_batch"],"dependency group exceeds bounded batch")
            candidate=picked+add
            for i,key in enumerate(candidate):
                row=ready[key][1]
                for prior in candidate[:i]:
                    if prior not in row["depends"] and set(row["files"])&set(ready[prior][1]["files"]):
                        raise ValueError("overlapping source ownership without explicit dependency")
                S.require(not any(ready[prior][0]["commit"]==ready[key][0]["commit"] for prior in candidate[:i]),"duplicate revision")
            picked=candidate;routine_id=g["routine"]
        except ValueError as e:
            reasons[k]=str(e)
            if target==k:return [],reasons
    if target is not None and target not in picked:return [],reasons
    return [ready[k] for k in picked],reasons

def set_claim(root,c):
    S.atomic(S.claim_path(root,c["id"]),c)

def mark_grants(root,c,status):
    for k in c["ids"]:
        p=S.grant_path(root,k);g=S.load(p)
        S.require(g and g["claim"] in (None,c["id"]),"Grant has competing claim")
        desired=status.get(k,"claimed")
        if g["claim"]!=c["id"] or g["status"]!=desired:
            g.update(claim=c["id"],revision=g["revision"]+1,status=desired)
            S.atomic(p,g)

def begin_claim(root,selected,at,*,reservation=None):
    c=dict(version=1,id=reservation or uuid.uuid4().hex,ids=[g["id"] for g,r,p in selected],
           pins={g["id"]:g["commit"] for g,r,p in selected},record_sha256={g["id"]:g["record_sha256"] for g,r,p in selected},
           pending_semantic_sha256={g["id"]:S.semantic_digest(r) for g,r,p in selected},
           tests={g["id"]:r["tests"] for g,r,p in selected},routine=selected[0][2],created_at=at,
           state="ready",stage="freeze",batch=None,accepted=[],attempt=1,stage_runs=0,attempt_runs=0,consecutive_yields=0,
           not_before=0,child=None,uncertain=False,reason="eligible exact cohort",publication_authority=False)
    # Claim-first provides a recoverable reservation even if interrupted
    # before every grant update. Planner excludes IDs in ALL claim records.
    set_claim(root,c);mark_grants(root,c,{})
    return c

def active_claim(root,runner=None):
    claims=S.records(root,"Claims")
    for c in claims.values():
        if c["state"]=="running":
            child=c.get("child")
            if (type(c.get("attempt")) is not int or c["attempt"]<1 or type(c.get("stage_runs")) is not int or c["stage_runs"]<1 or c.get("stage") not in STAGES or (child is not None and not S.valid_process_identity(child))):
                c.update(state="recovery_hold",uncertain=True,reason="Malformed durable attempt or process identity; explicit Core recovery required")
                set_claim(root,c);continue
            if child is not None and alive(child):return c
            # A durable stage exit is recoverable, but a dead/stale PID alone
            # is never success. Replay only the exact recorded stage outcome.
            d=S.directory(root)/"Attempts"/c["id"]/f'{c["stage_runs"]:03d}-{c["stage"]}'
            started=S.load(d/"start.json");ended=S.load(d/"exit.json")
            binding=dict(claim=c["id"],stage=c["stage"],attempt=c["attempt"],stage_run=c["stage_runs"])
            exact_fields=bool(type(started) is dict and type(ended) is dict and all(type(started.get(k)) is type(v) and type(ended.get(k)) is type(v) and started[k]==ended[k]==v for k,v in binding.items())
                              and ended.get("start_sha256")==c.get("start_sha256")==digest(d/"start.json") and "child" in ended and type(ended.get("code")) is int and type(ended.get("finished")) in (int,float) and 0<ended["finished"]<=1e12 and type(started.get("before_sessions")) is list)
            child_exact=False
            if exact_fields:
                if child is None:
                    # The only legitimate no-launch terminal is safe deferral.
                    child_exact=ended["code"]==75 and ended["child"] is None and not (d/"child.json").exists()
                else:
                    observed=S.load(d/"child.json")
                    child_exact=(S.valid_process_identity(ended["child"]) and S.valid_process_identity(observed)
                                 and ended["child"]==observed==child)
            exact=exact_fields and child_exact
            if runner is not None and exact:
                stage=c["stage"];c["child"]=None
                try:finish_stage(root,c,runner,ended["code"],started["before_sessions"],ended["finished"])
                except Exception as ex:c.update(state="recovery_hold",uncertain=True,reason="recovered terminal evidence invalid: "+repr(ex))
                outcome=dict(stage=stage,state=c["state"],reason=c["reason"],result=c.get("result"),publication_authority=False)
                if not (d/"outcome.json").exists():S.atomic(d/"outcome.json",outcome)
                else:S.require(S.load(d/"outcome.json")==outcome,"Recovered terminal disagrees with recorded outcome")
                set_claim(root,c)
            else:
                c.update(state="recovery_hold",uncertain=True,child=None,reason="worker lost before durable stage exit; reconcile exact archived batch/receipts")
                set_claim(root,c)
    active=[c for c in claims.values() if c["state"] in ACTIVE]
    S.require(len(active)<=1,"Multiple active scheduler claims: operator reconciliation required")
    return active[0] if active else None

def inspect_batch(root,c):
    """Read only exact new frozen metadata, never assign publication rights."""
    found=[]
    folder=Path(root)/"Active"
    for path in folder.glob("*/batch.json") if folder.exists() else ():
        b=S.load(path);ids=b.get("ids",[])
        if not ids or b.get("scheduler_claim")!=c["id"] or b.get("batch")!=path.parent.name:continue
        try:found.append(S.validate_frozen(root,c,b))
        except (ValueError,KeyError,TypeError,OSError):continue
    S.require(len(found)<=1,"Ambiguous frozen batch")
    return found[0] if found else None

def owner_priority_pending(root):
    """Respect existing explicit Owner Preview priority reservation, if held."""
    path=Path(root).parent.parent/"owner-preview-priority.lock"
    if not path.exists():return False
    if path.is_symlink() or path.resolve()!=path.absolute():return True
    try:
        with path.open("r+b") as f:
            f.seek(0)
            if os.name=="nt":
                import msvcrt
                msvcrt.locking(f.fileno(),msvcrt.LK_NBLCK,1)
                f.seek(0);msvcrt.locking(f.fileno(),msvcrt.LK_UNLCK,1)
            else:
                import fcntl
                fcntl.flock(f,fcntl.LOCK_EX|fcntl.LOCK_NB)
                fcntl.flock(f,fcntl.LOCK_UN)
        return False
    except OSError:return True

class ProductionRunner:
    """The only production commands are the existing trusted tools."""
    def __init__(self,root=ROOT,repo=HERE):
        self.root=Path(root);self.repo=Path(repo)
        S.require(self.root==ROOT and self.repo==HERE,"Production dispatcher only accepts trusted host root/tool checkout")
    def busy(self):
        # A distinct light scheduler mutex is NOT the Unreal lease.
        if (self.root.parent.parent/"gaming-mode.gate").exists() or owner_priority_pending(self.root):return True
        import FoundryNative as native
        return native.busy()
    def run(self,stage,c,started,attempt_dir):
        if self.busy():return 75
        if stage=="freeze":
            r=c["routine"]
            args=[sys.executable,"-B",str(self.repo/"Tools/FoundryBatch.py"),r["baseline"],
                  *[k+":"+c["pins"][k] for k in c["ids"]],"--profile",r["profile"]]
            for a in r["assets"]:args+=["--asset",a]
            for key in c["ids"]:args+=["--record-sha",key+":"+c["record_sha256"][key]]
            args+=["--scheduler-claim",c["id"]]
        elif c["routine"].get("kind")=="foundry_portable_beam_v1":
            S.require(stage=="test","Portable adapter never enters native prepare/build")
            args=[sys.executable,"-B",str(self.repo/"Tools/FoundryPortableDispatch.py"),c["id"],uuid.uuid4().hex]
        else:
            S.require(stage in ("prepare","build","test") and S.ID.fullmatch(c["batch"] or ""),"Invalid native stage or batch")
            args=[sys.executable,"-B",str(self.repo/"Tools/FoundryNative.py"),c["batch"],stage]
        S.atomic(attempt_dir/"command.json",dict(argv=args,stage=stage,claim=c["id"],publication_authority=False))
        flags=(getattr(subprocess,"CREATE_NO_WINDOW",0)|getattr(subprocess,"BELOW_NORMAL_PRIORITY_CLASS",0))
        with (attempt_dir/"process.log").open("xb") as out:
            with subprocess.Popen(args,cwd=self.repo,stdout=out,stderr=subprocess.STDOUT,creationflags=flags) as child:
                started(identity(child.pid))
                # The existing native lease owns player-priority yield and
                # always reaps its own process. Never kill an unrelated PID.
                return child.wait()
    def batch(self,c):
        from Foundry import git
        b=inspect_batch(self.root,c)
        if b:S.require(git("rev-parse","refs/foundry/"+b["batch"],cwd=self.repo)==b["combined"],"Exact Core frozen source ref changed")
        return b
    def test_snapshot(self,c):
        from FoundryPortableBeam import specialist,proof
        if specialist(c.get("routine",{})):return proof(self.root,self.repo,c)
        p=self.root/"Active"/c["batch"]/"build.json"
        build=S.load(p)
        S.require(isinstance(build,dict) and set(build)=={"combined","dll"} and build["combined"]==c["combined"] and isinstance(build["dll"],str) and re.fullmatch(r"[a-f0-9]{64}",build["dll"]),"Exact frozen build proof before native dispatch")
        return digest(p)
    def sessions(self,c):
        from FoundryPortableBeam import specialist,sessions
        if specialist(c.get("routine",{})):return sessions(self.root,c)
        d=self.root/"Results"/c["batch"]
        return {p.name for p in d.iterdir() if p.is_dir()} if d.exists() else set()
    def results(self,c,before):
        """Bind only new paired Write/Read session and per-contribution receipts."""
        from FoundryPortableBeam import specialist,results
        if specialist(c.get("routine",{})):return results(self.root,c,before)
        d=self.root/"Results"/c["batch"];new=self.sessions(c)-set(before);sessions=[]
        if not new:return dict(complete=False,per_submission={},evidence=[])
        proof=self.root/"Active"/c["batch"]/"build.json"
        build=S.load(proof)
        S.require(isinstance(build,dict) and set(build)=={"combined","dll"} and build["combined"]==c["combined"] and isinstance(build["dll"],str) and re.fullmatch(r"[a-f0-9]{64}",build["dll"]),"Exact frozen build fingerprint required")
        build_digest=digest(proof)
        if "record_sha256" in c:S.require(c.get("build_proof_sha256")==build_digest,"Frozen build proof changed since native dispatch")
        evidence=[dict(path=str(proof),sha256=build_digest)]
        for sid in sorted(new):
            p=d/sid/"session.json"
            S.require(S.ID.fullmatch(sid) and p.is_file(),"Missing or invalid fresh native session receipt")
            q=S.load(p)
            S.require(q["session"]==sid and q["batch"]==c["batch"] and q["combined"]==c["combined"] and q["phase"] in ("Write","Read") and S.ID.fullmatch(q["pair"]) and q["dll"]==build["dll"] and type(q["exit"]) is int,"Mismatched session identity or frozen DLL")
            pid_path=p.parent/"pid.json"
            process=S.load(pid_path)
            if q["pid"] is not None:
                S.require(type(q["pid"]) is int and q["pid"]>0 and type(q["started"]) in (int,float) and math.isfinite(q["started"]) and q["started"]>0,"Invalid native process identity")
                profile=str(self.root.parent.parent/"Tests"/("WayfinderTest-Foundry-"+q["pair"]))
                S.require(q["profile"]==profile and process==dict(pid=q["pid"],started=q["started"],profile=profile),"Exact native PID/start/private profile receipt differs")
                evidence.append(dict(path=str(pid_path),sha256=digest(pid_path)))
            else:
                S.require(process is None and q["started"] is None and q["profile"] is None,"Unlaunched session has process/profile evidence")
            for name,value in (("map","L_Windward"),("mode","Development Editor -game"),("requestedResolution",[1280,720])):
                S.require(name not in q or q[name]==value,"Unexpected native world/mode/resolution")
            sessions.append(q)
        writes=[q for q in sessions if q["phase"]=="Write"];reads=[q for q in sessions if q["phase"]=="Read"]
        S.require(len(writes)<=1 and len(reads)<=1,"Unexpected sessions in one attempt")
        expected={name for k in c["accepted"] for name in c["tests"][k]}
        if not writes:return dict(complete=False,per_submission={},evidence=[])
        a=writes[0];b=reads[0] if reads else None
        if b:
            S.require(a["pair"]==b["pair"] and a["dll"]==b["dll"],"Cold recovery not exact pair")
            if b["pid"] is not None:
                S.require(a["pid"] is not None and a["pid"]!=b["pid"] and a["started"]<b["started"] and a["profile"]==b["profile"],"Cold recovery not exact distinct process/start/private profile")
        per={}
        from FoundryResults import outcomes
        for q in sessions:
            p=d/q["session"]/"session.json";evidence.append(dict(path=str(p),sha256=digest(p)))
            S.require(isinstance(q["results"],dict) and set(q["results"])<=expected,"Unexpected native case outside frozen roster")
            log=p.parent/"Unreal.log"
            # Existing native parser proves exact actual process/case terminal.
            # A forged or stale JSON result cannot establish a scheduler PASS.
            if log.is_file():
                S.require(log.resolve()==log.absolute() and q["evidence"]==[str(log)],"Exact same-session raw log")
                raw=log.read_text(errors="replace")
                actual=outcomes(raw,q["pid"],list(q["results"]),q["phase"],q["exit"])
                island=re.search(r"GENESIS_ISLAND digest=(\w+)",raw)
                S.require("islandDigest" not in q or q["islandDigest"]==(island.group(1) if island else None),"Native island digest differs from raw session")
                S.require(actual==q["results"],"Raw native outcome disagrees with receipt")
                evidence.append(dict(path=str(log),sha256=digest(log)))
            else:
                S.require(not q["pid"] and not q["evidence"] and all(x["outcome"]!="pass" for x in q["results"].values()),"Native evidence missing")
            for k in c["accepted"]:
                f=d/q["session"]/(k+".json");row=S.load(f)
                S.require(row and row["id"]==k and row["revision"]==c["pins"][k] and row["batch"]==c["batch"] and row["combined"]==c["combined"] and row["session"]==q["session"] and row["pair"]==q["pair"] and row["pid"]==q["pid"] and row["dll"]==q["dll"] and row["phase"]==q["phase"],"Exact per-submission native receipt")
                # Every per-contribution row repeats the native session metadata.
                # When present, bind the ancillary native fields too; never let
                # a row advertise a different exit, profile or log than its owner.
                common=("started","profile","exit","evidence","map","mode","requestedResolution","islandDigest","elapsed")
                S.require(all(name not in q or name in row and row[name]==q[name] for name in common),"Per-submission native metadata differs from session")
                S.require(type(row["tests"]) is list and len(row["tests"])==len(c["tests"][k]) and {x["name"] for x in row["tests"]}==set(c["tests"][k]),"Exact unique expected test roster")
                for test in row["tests"]:
                    observed=q["results"].get(test["name"])
                    if observed:
                        S.require(test["outcome"]==observed["outcome"] and all(name not in test or test[name]==observed.get(name) for name in ("actual","seconds","world","clean","failure")),"Per-test outcome disagrees")
                    else:S.require(test["outcome"]=="skipped","Unobserved test cannot pass")
                evidence.append(dict(path=str(f),sha256=digest(f)))
        complete=bool(b and set(a["results"])==expected and set(b["results"])==expected and a["exit"]==b["exit"]==0)
        for k in c["ids"]:
            if k not in c["accepted"]:per[k]={"outcome":"blocked","reason":"not accepted by actual freeze","tests":{}};continue
            tests={}
            for n in c["tests"][k]:
                wa=a["results"].get(n,{}).get("outcome","not_run")
                ra=b["results"].get(n,{}).get("outcome","not_run") if b else "not_run"
                if wa==ra=="pass" and b and a["pid"] and b["pid"]:status="pass"
                elif "fail" in (wa,ra):status="fail"
                elif "interrupted" in (wa,ra):status="interrupted"
                elif "blocked" in (wa,ra):status="blocked"
                else:status="not_run"
                tests[n]=dict(outcome=status,write=wa,read=ra)
            per[k]=dict(outcome="pass" if all(x["outcome"]=="pass" for x in tests.values()) else "not_pass",tests=tests)
        return dict(complete=complete and all(per[k]["outcome"]=="pass" for k in c["accepted"]),per_submission=per,evidence=evidence)

def finish_stage(root,c,runner,code,before,at):
    if code==75:
        if c["stage"]=="test":
            try:c["result"]=runner.results(c,before)
            except Exception as ex:c["result"]=dict(complete=False,per_submission={},evidence=[],unverified_interrupted_receipt=repr(ex))
        c["consecutive_yields"]+=1
        if c["consecutive_yields"]>=MAX_YIELDS:
            c.update(state="held",reason="bounded repeated player/lease deferrals; operator retry required")
        else:
            c.update(state="deferred",not_before=at+min(60,2**c["consecutive_yields"]),reason="safe player/worker deferral; no case pass inferred")
        return
    if c["stage"]=="freeze":
        b=runner.batch(c)
        if code!=0 or not b:
            # An all-blocked terminal is known and local. Partial active
            # ownership or absent terminal metadata needs global reconciliation.
            blocked=all((Path(root)/"Blocked"/(k+".json")).is_file() and
                        (Path(root)/"Blocked"/(k+".reason.json")).is_file() for k in c["ids"])
            c.update(state="held" if blocked and not b else "recovery_hold",
                     reason="actual freeze incomplete; inspect Pending/Active/Blocked",
                     uncertain=not(blocked and not b));return
        c.update(batch=b["batch"],combined=b["combined"],accepted=b["ids"],stage="test" if c["routine"].get("kind")=="foundry_portable_beam_v1" else "prepare",state="ready",reason="actual frozen batch")
        mark_grants(root,c,{k:"blocked" for k in c["ids"] if k not in c["accepted"]})
    elif c["stage"]=="test":
        result=runner.results(c,before);c["result"]=result
        if code==0 and result["complete"]:
            c.update(state="completed",reason="actual portable Beam receipts; native not run; no publication" if c["routine"].get("kind")=="foundry_portable_beam_v1" else "actual fresh paired native receipts; no publication")
            mark_grants(root,c,{k:"completed" if k in c["accepted"] else "blocked" for k in c["ids"]})
        else:
            c.update(state="failed",reason="actual native terminal without complete proof; preserve per-case results")
    elif code!=0:
        c.update(state="failed",reason="actual "+c["stage"]+" exit "+str(code))
    else:
        c.update(stage=STAGES[STAGES.index(c["stage"])+1],state="ready",reason="actual stage exit zero")
    c["consecutive_yields"]=0;c["not_before"]=0

def run_once(root=ROOT,runner=None,*,manual=False,clock=now,lifecycle_token=None):
    """One bounded stage. Process startup explicit; never auto-start a service."""
    root=Path(root)
    from FoundryLifecycle import should_stop
    if lifecycle_token is not None and should_stop(root,lifecycle_token):return "lifecycle-stop"
    if (root.parent.parent/"gaming-mode.gate").exists():return "gaming"
    runner=runner or ProductionRunner(root)
    with S.mutex(root,"worker",wait=0):
        import FoundryExactAdmission as E
        if not E.current(root) and S.read_control(root)["mode"]=="auto" and not runner.busy():
            from FoundryAutoAdmission import policies,scan
            if any(p["enabled"] for p in policies(root)["policies"].values()):scan(root,clock())
        with S.mutex(root):
            worker=dict(**identity(os.getpid()),heartbeat=clock())
            S.atomic(S.directory(root)/"Worker.json",worker)
            control=S.read_control(root);S.validate_control(control)
            if lifecycle_token is not None and should_stop(root,lifecycle_token):return "lifecycle-stop"
            if control["mode"]=="paused":return "paused"
            if runner.busy():return "player-or-native-busy"
            policy=E.current(root)
            reservation=None
            if policy:
                if manual or control["mode"]!="auto" or control["request"]:return "exact-manual-hold"
                if root==ROOT:
                    import FoundryLifecycle as L
                    owner=L.read(root)
                    if lifecycle_token is None or owner["state"]!="running" or owner["token"]!=lifecycle_token or owner["worker"]!=L.identity():
                        return "managed-worker-required"
                reservation=E.reserve(root,policy,clock)
                if not reservation:return "exact-idle"
            c=active_claim(root,runner)
            if c and c["state"]=="running":return "in-flight-recovery-wait"
            if any(x["state"]=="recovery_hold" and x.get("uncertain") for x in S.records(root,"Claims").values()):return "recovery-hold"
            if c is None:
                if control["mode"]=="draining":
                    control.update(mode="manual",generation=control["generation"]+1,request=None);S.atomic(S.directory(root)/"Control.json",control)
                    return "drained"
                if not(manual or control["mode"]=="auto" or control["request"]):return "manual"
                target=control["request"]["target"] if control["request"] else None
                if policy:target=policy["pins"]["id"]
                chosen,reasons=plan_candidates(root,clock(),target)
                if policy:S.require([g["id"] for g,r,p in chosen]==[target],"Exact singleton required")
                preserve_request=False
                if not chosen and target is not None and control["mode"]=="auto":
                    # A blocked run-now target remains requested, but must not
                    # stall independent automatically admitted work.
                    independent,more=plan_candidates(root,clock())
                    chosen=independent;reasons={**reasons,**more};preserve_request=True
                S.atomic(S.directory(root)/"Evaluation.json",dict(at=clock(),reasons={k:str(v)[:512] for k,v in list(reasons.items())[:96]},omitted_reasons=max(0,len(reasons)-96),selected=[x[0]["id"] for x in chosen]))
                if not chosen:return "no-eligible-work"
                c=begin_claim(root,chosen,clock(),reservation=reservation)
                if control["request"] and not preserve_request:
                    control.update(request=None,generation=control["generation"]+1);S.atomic(S.directory(root)/"Control.json",control)
            if policy:
                E.dispatch(root,policy,c,reservation,STAGES,HERE)
            elif any(E.marker(root,k).exists() for k in c["ids"]):
                return "exact-policy-required"
            if c["not_before"]>clock():return "deferred"
            if c.get("attempt_runs",c["stage_runs"])>=MAX_STAGE_RUNS:
                c.update(state="held",reason="bounded stage attempts exhausted");set_claim(root,c);return "held"
            # Never run against a routine disabled after admission.
            current=S.registry(root)["routines"].get(c["routine"]["id"])
            if not current or not current["enabled"]:
                c.update(state="held",reason="trusted routine disabled");set_claim(root,c);return "held"
            if c["stage"]=="freeze":
                try:
                    for k in c["ids"]:S.require(S.pending(root,k)[1]==c["record_sha256"][k],"Exact reviewed Pending changed before freeze")
                except (ValueError,KeyError,TypeError,OSError) as e:
                    c.update(state="held",uncertain=True,reason=str(e));set_claim(root,c);return "held"
            if c["stage"]!="freeze":
                try:S.validate_frozen(root,c,S.load(root/"Active"/c["batch"]/"batch.json"))
                except (ValueError,KeyError,TypeError,OSError) as e:
                    c.update(state="recovery_hold",uncertain=True,reason="Frozen record integrity: "+str(e));set_claim(root,c);return "recovery_hold"
            c["stage_runs"]+=1;c["attempt_runs"]=c.get("attempt_runs",0)+1;c.update(state="running",child=None,start_sha256=None,reason="starting fixed stage",uncertain=False)
            try:
                before=sorted(runner.sessions(c)) if c["stage"]=="test" else []
                if c["stage"]=="test" and hasattr(runner,"test_snapshot"):c["build_proof_sha256"]=runner.test_snapshot(c)
            except (ValueError,KeyError,TypeError,OSError) as e:
                c.update(state="recovery_hold",uncertain=True,reason="Native dispatch snapshot unavailable: "+str(e));set_claim(root,c);return "recovery_hold"
            stage=c["stage"];attempt_dir=S.directory(root)/"Attempts"/c["id"]/f'{c["stage_runs"]:03d}-{stage}'
            # Commit intent before mkdir; a crash between these steps is a
            # recoverable uncertainty, never a second execution of that path.
            set_claim(root,c)
            binding=dict(claim=c["id"],stage=stage,attempt=c["attempt"],stage_run=c["stage_runs"])
            try:
                attempt_dir.mkdir(parents=True)
                S.atomic(attempt_dir/"start.json",dict(**binding,before_sessions=before,worker=worker))
                c["start_sha256"]=digest(attempt_dir/"start.json");set_claim(root,c)
            except (ValueError,OSError) as e:
                c.update(state="recovery_hold",uncertain=True,reason="Attempt intent directory unavailable: "+str(e));set_claim(root,c);return "recovery_hold"
        def started(child):
            with S.mutex(root):
                S.require(S.valid_process_identity(child) and c.get("child") is None,"Invalid or duplicate actual stage child identity")
                c["child"]=child;set_claim(root,c)
                S.atomic(attempt_dir/"child.json",child)
        try:code=runner.run(stage,c,started,attempt_dir)
        except BaseException as e:
            with S.mutex(root):
                c.update(state="recovery_hold",reason="stage wrapper exception: "+repr(e),uncertain=True)
                if not c.get("child") or not alive(c["child"]):c["child"]=None
                set_claim(root,c);S.atomic(attempt_dir/"exit.json",dict(error=repr(e),uncertain=True,publication_authority=False))
            raise
        with S.mutex(root):
            # Archive actual child exit before updating the next stage.
            S.atomic(attempt_dir/"exit.json",dict(**binding,start_sha256=c["start_sha256"],child=c.get("child"),code=code,finished=clock(),publication_authority=False))
            if digest(attempt_dir/"start.json")!=c["start_sha256"]:
                c.update(state="recovery_hold",uncertain=True,child=None,reason="Attempt start receipt changed during execution");set_claim(root,c);return "recovery_hold"
            if isinstance(runner,ProductionRunner) and (type(code) is not int or (code!=75 and not S.valid_process_identity(c.get("child")))):
                c.update(state="recovery_hold",uncertain=True,reason="Actual stage terminal has no exact launched process");set_claim(root,c);return "recovery_hold"
            c["child"]=None
            try:finish_stage(root,c,runner,code,before,clock())
            except Exception as e:c.update(state="recovery_hold",uncertain=True,reason="terminal evidence invalid: "+repr(e))
            S.atomic(attempt_dir/"outcome.json",dict(stage=stage,state=c["state"],reason=c["reason"],result=c.get("result"),publication_authority=False))
            set_claim(root,c)
            return c["state"]

def wait_change(root,seconds=15):
    """Event-driven Windows directory notification with bounded fallback."""
    seconds=max(.2,min(30,seconds))
    if os.name=="nt":
        import ctypes
        from ctypes import wintypes
        k=ctypes.WinDLL("kernel32",use_last_error=True)
        k.FindFirstChangeNotificationW.argtypes=[wintypes.LPCWSTR,wintypes.BOOL,wintypes.DWORD];k.FindFirstChangeNotificationW.restype=wintypes.HANDLE
        k.WaitForSingleObject.argtypes=[wintypes.HANDLE,wintypes.DWORD];k.WaitForSingleObject.restype=wintypes.DWORD
        k.FindCloseChangeNotification.argtypes=[wintypes.HANDLE]
        handle=k.FindFirstChangeNotificationW(str(root),True,1|2|16)
        if handle not in (None,ctypes.c_void_p(-1).value):
            try:
                result=k.WaitForSingleObject(handle,int(seconds*1000))
                if result==0:return "notification"
                if result==258:return "timeout"
            finally:k.FindCloseChangeNotification(handle)
    time.sleep(seconds)
    return "fallback"

def serve(root=ROOT,runner=None,*,lifecycle_token=None):
    import FoundryLifecycle as lifecycle
    runner=runner or ProductionRunner(root)
    with S.mutex(root,"daemon",wait=0):
        token=lifecycle.enter(root,lifecycle_token);clean=False
        try:
            while True:
                if lifecycle.should_stop(root,token):clean=True;break
                try:status=run_once(root,runner,lifecycle_token=token)
                except ValueError as e:
                    print("Foundry scheduler hold:",e,flush=True);status="hold"
                if status=="lifecycle-stop" or lifecycle.should_stop(root,token):clean=True;break
                if status=="exact-idle":
                    # The worker log lives inside the watched directory. Write
                    # only after closing the notifier to avoid waking ourselves.
                    awaiting=time.time_ns()
                    wake=wait_change(root)
                    print("exact-wake",awaiting,time.time_ns(),wake,flush=True)
                elif status not in ("ready","completed"):wait_change(root)
        finally:lifecycle.finish(root,token,clean=clean)
            # A completed batch can immediately admit the next compatible cohort;
            # each phase rechecks the existing owner/native/queue/gaming guards.

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("action",choices=("status","once","worker"));p.add_argument("--reviewed-local-host",action="store_true");p.add_argument("--lifecycle-token")
    a=p.parse_args()
    if a.action=="status":print(json.dumps(S.read_status(ROOT),indent=2));return
    S.require(a.reviewed_local_host,"Explicit reviewed local host required")
    if a.action=="once":
        S.require(a.lifecycle_token is None,"One-shot cannot use worker token")
        with S.mutex(ROOT,"daemon",wait=0):print(run_once(ROOT,manual=True))
        return
    serve(ROOT,lifecycle_token=a.lifecycle_token)
if __name__=="__main__":main()

"""Foundry local automation state. No subprocess, native lease or publication.

All mutations are serialized by a short state mutex, never the Unreal worker.
A missing configuration is manual/fail-closed. First trusted routine install
creates AUTO; an existing explicit operator choice is never overwritten.
"""
from contextlib import contextmanager
import hashlib
import json
import math
import os
from pathlib import Path
import re
import time
import uuid

MODES={"manual","auto","paused","draining"}
ID=re.compile(r"[a-f0-9]{32}")
SHA=re.compile(r"[a-f0-9]{40}")
ROUTINE=re.compile(r"[a-z][a-z0-9-]{0,47}")
CASES={"Material","Quartermaster","Artisan"}
MAX_RECORD=65536

def valid_process_identity(record):
    return (type(record) is dict and set(record)=={"pid","started"} and type(record["pid"]) is int
            and 0<record["pid"]<=2**32-1 and type(record["started"]) in (int,float)
            and 0<record["started"]<=1e12)

def require(ok,msg):
    if not ok: raise ValueError(msg)

def directory(root):
    return Path(root)/"Scheduler"

def decode_record(raw):
    def pairs(items):
        obj={}
        for k,v in items:
            require(k not in obj,"Duplicate JSON input key: "+k)
            obj[k]=v
        return obj
    def constant(value):raise ValueError("Non-finite JSON input: "+value)
    return json.loads(raw,object_pairs_hook=pairs,parse_constant=constant)

def load(path,default=None):
    if not path.exists(): return default
    require(path.is_file() and not path.is_symlink() and path.resolve()==path.absolute() and path.stat().st_size<=MAX_RECORD,
            "Invalid scheduler record: "+str(path))
    return decode_record(path.read_bytes())

def atomic(path,data):
    require(not path.is_symlink(),"Refuse scheduler symlink")
    raw=json.dumps(data,sort_keys=True,indent=2).encode()
    require(len(raw)<=MAX_RECORD,"Scheduler record too large")
    path.parent.mkdir(parents=True,exist_ok=True)
    require(path.parent.resolve()==path.parent.absolute(),"Refuse redirected scheduler directory")
    tmp=path.with_name(path.name+"."+uuid.uuid4().hex+".tmp")
    try:
        with tmp.open("xb") as f:
            f.write(raw);f.flush();os.fsync(f.fileno())
        # Windows readers (including the worker and dashboard) may briefly
        # deny delete sharing. Keep the same fsynced payload and the caller's
        # state mutex; do not overwrite the target in place or recycle a
        # generation. Permanent denial still fails closed.
        deadline=time.monotonic()+1.0
        delay=.02
        while True:
            try:
                os.replace(tmp,path)
                break
            except PermissionError as exc:
                remaining=deadline-time.monotonic()
                if os.name!="nt" or getattr(exc,"winerror",None) not in (5,32,33) or remaining<=0:
                    raise
                time.sleep(min(delay,remaining))
                delay=min(.08,delay*2)
    finally:
        if tmp.exists():tmp.unlink()

@contextmanager
def mutex(root,name="state",wait=2.0):
    """Short interprocess file lock; no Unreal worker lock is acquired."""
    folder=directory(root);folder.mkdir(parents=True,exist_ok=True)
    require(folder.resolve()==folder.absolute(),"Refuse redirected scheduler directory")
    p=folder/(name+".lock");require(not p.is_symlink(),"Refuse lock symlink")
    with p.open("a+b") as f:
        f.seek(0,os.SEEK_END)
        if f.tell()==0:f.write(b"\0");f.flush()
        until=time.monotonic()+wait
        while True:
            try:
                f.seek(0)
                if os.name=="nt":
                    import msvcrt
                    msvcrt.locking(f.fileno(),msvcrt.LK_NBLCK,1)
                else:
                    import fcntl
                    fcntl.flock(f,fcntl.LOCK_EX|fcntl.LOCK_NB)
                break
            except OSError:
                if time.monotonic()>=until: raise ValueError("Scheduler "+name+" lock busy")
                time.sleep(.05)
        try:yield
        finally:
            f.seek(0)
            if os.name=="nt":msvcrt.locking(f.fileno(),msvcrt.LK_UNLCK,1)
            else:fcntl.flock(f,fcntl.LOCK_UN)

def read_control(root):
    return load(directory(root)/"Control.json",dict(version=1,generation=0,mode="manual",request=None))

def validate_control(c):
    require(c["version"]==1 and type(c["generation"]) is int and c["generation"]>=0 and c["mode"] in MODES,"Invalid scheduler control")

def set_control(root,mode,expected_generation):
    require(mode in MODES,"Invalid scheduler mode")
    with mutex(root):
        c=read_control(root);validate_control(c)
        require(c["generation"]==expected_generation,"Stale scheduler control generation")
        c.update(mode=mode,generation=c["generation"]+1,request=None)
        atomic(directory(root)/"Control.json",c)
        return c

def registry(root):
    return load(directory(root)/"Registry.json",dict(version=1,generation=0,routines={}))

def valid_routine(r):
    from FoundryPortableBeam import specialist,validate_routine as portable
    if specialist(r):
        portable(r)
        require(ROUTINE.fullmatch(r["id"]) and SHA.fullmatch(r["baseline"]) and type(r["enabled"]) is bool,"Exact portable routine identity")
        return r
    require(set(r)=={"id","baseline","profile","assets","cases","max_batch","enabled","compatibility"},"Exact routine schema; arbitrary commands forbidden")
    require(ROUTINE.fullmatch(r["id"]) and SHA.fullmatch(r["baseline"]) and r["profile"]=="default","Exact named trusted routine and base")
    require(type(r["enabled"]) is bool and type(r["max_batch"]) is int and 1<=r["max_batch"]<=12,"Invalid routine admission limits")
    require(type(r["compatibility"]) is str and 0<len(r["compatibility"])<=120,"Exact compatibility class")
    require(type(r["assets"]) is list and len(r["assets"])<=32 and all(type(x) is str and 0<len(x)<=120 for x in r["assets"]) and len(set(r["assets"]))==len(r["assets"]),"Exact named asset requirements")
    require(type(r["cases"]) is list and r["cases"] and len(set(r["cases"]))==len(r["cases"]) and set(r["cases"])<=CASES,"Only existing trusted Foundry native cases")
    return r

def enabled_routines(reg):
    """Validate the complete registry before selecting any executable routine.

    Retain the known receipt-only entry unchanged. It cannot be registered,
    enabled or dispatched through valid_routine in the ordinary worker.
    """
    require(type(reg) is dict and set(reg)=={"version","generation","routines"}
            and type(reg["version"]) is int and reg["version"]==1
            and type(reg["generation"]) is int and reg["generation"]>=0
            and type(reg["routines"]) is dict, "Invalid routine registry")
    enabled={}
    for key,r in reg["routines"].items():
        require(type(r) is dict and type(key) is str and ROUTINE.fullmatch(key)
                and r.get("id")==key, "Routine key mismatch")
        from FoundryPortableBeam import specialist
        if specialist(r):
            if valid_routine(r)["enabled"]:enabled[key]=r
        elif "kind" in r:
            from FoundryFirstValleyReview import KIND, CASE, COMPATIBILITY
            require(set(r)=={"id","baseline","profile","assets","cases","max_batch",
                             "enabled","compatibility","kind","reviewed_source"}
                    and r["enabled"] is False and r["kind"]==KIND
                    and r["cases"]==[CASE] and r["compatibility"]==COMPATIBILITY
                    and r["profile"]=="default" and r["assets"]==[]
                    and type(r["max_batch"]) is int and r["max_batch"]==1
                    and type(r["reviewed_source"]) is str and SHA.fullmatch(r["reviewed_source"])
                    and type(r["baseline"]) is str and SHA.fullmatch(r["baseline"])
                    and r["baseline"]!=r["reviewed_source"],
                    "Only an exact disabled First Valley record may be retained")
        elif valid_routine(r)["enabled"]:
            enabled[key]=r
    return enabled


def register_routine(root,routine,expected_generation):
    r=valid_routine(dict(routine))
    with mutex(root):
        reg=registry(root);require(reg["version"]==1 and reg["generation"]==expected_generation,"Stale routine registry generation")
        old=reg["routines"].get(r["id"])
        # Changing an already admitted routine invalidates its grants. Use a
        # new routine ID to change baseline/compatibility/cases deliberately.
        if old:
            require({k:v for k,v in old.items() if k!="enabled"}=={k:v for k,v in r.items() if k!="enabled"},"New routine identity required for changed policy")
        reg["routines"][r["id"]]=r;reg["generation"]+=1
        atomic(directory(root)/"Registry.json",reg)
        control=directory(root)/"Control.json"
        if not control.exists():
            atomic(control,dict(version=1,generation=1,mode="auto",request=None))
        return reg

def pending(root,key):
    require(ID.fullmatch(key),"Invalid submission ID")
    p=Path(root)/"Pending"/(key+".json")
    require(p.is_file() and not p.is_symlink() and p.resolve()==p.absolute() and p.stat().st_size<=MAX_RECORD,"Invalid or absent exact pending submission")
    raw=p.read_bytes();require(len(raw)<=MAX_RECORD,"Oversize pending submission")
    r=decode_record(raw)
    require(r["id"]==key and r["repository"]=="Kgray44/The-Unwritten-Lands" and r["sample"] is False and r["status"]=="pending" and SHA.fullmatch(r["commit"]) and SHA.fullmatch(r["base"]),"Invalid exact pending submission")
    return r,hashlib.sha256(raw).hexdigest()

def semantic_digest(row):
    return hashlib.sha256(json.dumps(row,sort_keys=True,separators=(",",":"),ensure_ascii=True,allow_nan=False).encode("utf8")).hexdigest()

def validate_pending(r,routine):
    require(not ({"batch","rollbackCommit","reviewedRecordSha256"}&set(r)),"Pending record contains frozen-only metadata")
    # Reject non-finite values in all submitted metadata as well as native fields.
    semantic_digest(r)
    valid_routine(routine)
    from FoundryPortableBeam import specialist,validate_pending as portable_pending
    if specialist(routine):portable_pending(r,routine)
    require(routine["enabled"],"Trusted routine paused")
    require(r["profile"]==routine["profile"] and r["compatibility"]==routine["compatibility"],"Different startup profile or compatibility")
    require(type(r["depends"]) is list and len(r["depends"])<=12 and all(ID.fullmatch(x) for x in r["depends"]) and r["id"] not in r["depends"] and len(set(r["depends"]))==len(r["depends"]),"Invalid dependencies")
    require(type(r["tests"]) is list and r["tests"] and len(set(r["tests"]))==len(r["tests"]) and set(r["tests"])<=set(routine["cases"]),"Only registered native case names")
    require(type(r["assets"]) is list and set(r["assets"])<=set(routine["assets"]),"Unadmitted asset requirement")
    require(type(r["files"]) is list and 0<len(r["files"])<=128 and len(set(r["files"]))==len(r["files"]) and all(isinstance(f,str) and f and not f.startswith(("/","\\\\")) and ":" not in f and ".." not in Path(f).parts for f in r["files"]),"Invalid source file list")
    return r

def records(root,kind):
    folder=directory(root)/kind
    if not folder.exists():return {}
    require(folder.is_dir() and folder.resolve()==folder.absolute(),"Invalid scheduler folder")
    # Bound each scan; refuse rather than silently hide a truncated queue.
    paths=list(folder.glob("*.json"));require(len(paths)<=4096,"Scheduler record limit; archive reviewed terminal receipts")
    return {p.stem:load(p) for p in paths}

def grant_path(root,key):
    require(ID.fullmatch(key),"Invalid grant ID")
    return directory(root)/"Grants"/(key+".json")

def claim_path(root,key):
    require(ID.fullmatch(key),"Invalid claim ID")
    return directory(root)/"Claims"/(key+".json")

def admit(root,submission_id,commit,routine_id,priority=0):
    require(type(priority) is int and -2<=priority<=2 and SHA.fullmatch(commit),"Invalid priority or revision")
    with mutex(root):
        import FoundryExactAdmission as E
        require(not E.current(root) and not E.marker(root,submission_id).exists(),"Exact policy owns admission")
        routine=registry(root)["routines"].get(routine_id);require(routine is not None,"Unknown trusted routine")
        r,digest=pending(root,submission_id);validate_pending(r,routine)
        require(r["commit"]==commit,"Reviewed revision changed")
        p=grant_path(root,submission_id);require(not p.exists(),"Submission already admitted; do not duplicate")
        g=dict(version=1,id=submission_id,commit=commit,routine=routine_id,record_sha256=digest,priority=priority,
               queued_at=time.time(),revision=1,status="ready",claim=None)
        atomic(p,g);return g

def grant_policy_enabled(root,g):
    """Unused standing grants follow current immutable standing policy identity."""
    if g.get("admitted_by")=="exact":
        import FoundryExactAdmission as E
        state=E.current(root)
        return bool(state and state["approval"]==g.get("approval") and state["pins"]["id"]==g["id"])
    if g.get("admitted_by")!="standing_policy":return True
    policy=load(directory(root)/"AutoPolicy.json",dict(version=1,generation=0,policies={}))["policies"].get(g.get("policy_id"))
    return bool(policy and policy["enabled"] and policy["routine"]==g["routine"])

def set_grant(root,submission_id,expected_revision,*,status=None,priority=None):
    with mutex(root):
        p=grant_path(root,submission_id);g=load(p);require(g is not None and g["revision"]==expected_revision,"Stale or absent grant")
        require(g["claim"] is None and g["status"] in ("ready","held") and not any(submission_id in c["ids"] for c in records(root,"Claims").values()),"Only unused ready/held grant can be changed")
        if status is not None:
            require(status in ("ready","held","cancelled","skipped"),"Invalid grant status")
            g["status"]=status
        if priority is not None:
            require(type(priority) is int and -2<=priority<=2,"Invalid priority");g["priority"]=priority
        g["revision"]+=1;atomic(p,g);return g

def request_run(root,expected_generation,target=None):
    with mutex(root):
        import FoundryExactAdmission as E
        require(not E.current(root),"Run requests disabled during exact AUTO")
        c=read_control(root);validate_control(c)
        require(c["generation"]==expected_generation and c["mode"] in ("manual","auto") and c["request"] is None,"Current mode or request does not permit run")
        if target is not None:
            g=load(grant_path(root,target));require(g and g["status"]=="ready" and g["claim"] is None and not any(target in c["ids"] for c in records(root,"Claims").values()),"Run-now target must be an admitted unused ready ID")
        if target is not None:require(grant_policy_enabled(root,g),"Standing policy disabled; target is not eligible")
        c["request"]={"target":target,"requested_at":time.time()};c["generation"]+=1
        atomic(directory(root)/"Control.json",c);return c

def validate_frozen(root,c,b):
    """A scheduler claim must own its exact immutable Active metadata.
    Manual or previously unrelated freezes are not adoptable by inference.
    """
    require(isinstance(b,dict) and b.get("scheduler_claim")==c["id"] and b.get("status")=="frozen" and ID.fullmatch(b.get("batch","")) and SHA.fullmatch(b.get("combined","")) and b.get("baseline")==c["routine"]["baseline"] and b.get("profile")==c["routine"]["profile"],"Exact scheduler-owned frozen batch required")
    ids=b.get("ids")
    require(type(ids) is list and ids and ids==[k for k in c["ids"] if k in ids],"Exact ordered frozen subset required")
    require(not c.get("batch") or (b["batch"],b["combined"],ids)==(c["batch"],c["combined"],c["accepted"]),"Frozen batch identity changed")
    hashes=b.get("active_record_sha256")
    require(type(hashes) is dict and set(hashes)==set(ids),"Exact frozen active record digests required")
    folder=Path(root)/"Active"/b["batch"]
    for k in ids:
        p=folder/(k+".json")
        require(p.is_file() and not p.is_symlink() and p.resolve()==p.absolute() and p.stat().st_size<=MAX_RECORD,"Invalid frozen record path")
        raw=p.read_bytes()
        require(len(raw)<=MAX_RECORD and hashes[k]==hashlib.sha256(raw).hexdigest(),"Frozen active record bytes changed")
        row=decode_record(raw)
        require(row["id"]==k and row["commit"]==c["pins"][k] and row["batch"]==b["batch"] and row["status"]=="active" and row["reviewedRecordSha256"]==c["record_sha256"][k] and row["tests"]==c["tests"][k],"Frozen record differs from admitted exact Pending identity")
        pending_row={name:v for name,v in row.items() if name not in ("batch","rollbackCommit","reviewedRecordSha256")}
        pending_row["status"]="pending"
        require(semantic_digest(pending_row)==c["pending_semantic_sha256"][k],"Frozen metadata changed relative to admitted Pending snapshot")
    return b

def retry(root,claim_id,expected_attempt):
    with mutex(root):
        p=claim_path(root,claim_id);c=load(p)
        require(c and type(c["attempt"]) is int and type(expected_attempt) is int and c["attempt"]==expected_attempt and c["state"] in ("failed","held","recovery_hold"),"Exact held claim required")
        import FoundryExactAdmission as E
        require(not E.current(root) and not any(E.marker(root,k).exists() for k in c["ids"]),
                "One-use admission cannot be retried")
        require(not any(k!=claim_id and other["state"] in ("ready","running","deferred") for k,other in records(root,"Claims").items()),"Another active claim owns scheduler slot; retry when it finishes")
        require(c.get("child") is None and not c.get("uncertain"),"Recovery requires independent reconciliation; do not replay uncertain phase")
        if c["stage"]=="freeze":
            require(not c.get("batch") and all(pending(root,k)[1]==c["record_sha256"][k] for k in c["ids"]),"Deferred freeze requires every exact original Pending record")
        else:
            require(c.get("batch") and c["stage"] in ("prepare","build","test"),"Exact frozen batch required")
            validate_frozen(root,c,load(Path(root)/"Active"/c["batch"]/"batch.json"))
        c.update(state="ready",reason="operator retry",not_before=0,consecutive_yields=0,attempt_runs=0,attempt=c["attempt"]+1)
        atomic(p,c);return c

def reconcile(root,claim_id,expected_attempt,*,reviewed_no_owned_process=False):
    """Clear an uncertainty HOLD only after explicit operator reconciliation.

    A dead PID never implies success. A partially claimed freeze is not
    automatically recycled. Frozen native work can be retried from the same
    proven batch only; previous attempts remain immutable.
    """
    require(reviewed_no_owned_process is True,"Explicit reviewed no-owned-process confirmation required")
    with mutex(root):
        p=claim_path(root,claim_id);c=load(p)
        require(c and type(c["attempt"]) is int and type(expected_attempt) is int and c["attempt"]==expected_attempt and c["state"]=="recovery_hold" and c.get("uncertain"),"Exact uncertain claim required")
        if c.get("child") is not None:
            require(valid_process_identity(c["child"]),"Invalid recorded child identity; independent Core recovery required")
            import psutil
            try:
                process=psutil.Process(c["child"]["pid"])
                require(process.create_time()!=c["child"]["started"] or not process.is_running(),"Exact owned process still live")
            except psutil.NoSuchProcess:pass
        if c["stage"]=="freeze" and not c.get("batch"):
            require(all(pending(root,k)[1]==c["record_sha256"][k] for k in c["ids"]),"Partial freeze needs manual Core reconciliation; no replay")
        else:
            require(ID.fullmatch(c.get("batch") or ""),"Missing exact frozen batch")
            folder=Path(root)/"Active"/c["batch"];b=load(folder/"batch.json")
            validate_frozen(root,c,b)
        c.update(state="held",uncertain=False,child=None,reason="operator reconciled absent owned process and exact original/frozen metadata; explicit retry still required")
        atomic(p,c);return c

def start_worker(root,expected_generation):
    import FoundryLifecycle as lifecycle
    return lifecycle.start(root,expected_generation)

def stop_worker(root,expected_generation):
    import FoundryLifecycle as lifecycle
    return lifecycle.stop(root,expected_generation)

def restart_worker(root,expected_generation):
    import FoundryLifecycle as lifecycle
    return lifecycle.stop(root,expected_generation,restart=True)

def read_status(root):
    root=Path(root)
    import FoundryLifecycle as lifecycle
    return dict(control=read_control(root),routines=registry(root),lifecycle=lifecycle.status(root),auto_policies=load(directory(root)/"AutoPolicy.json",dict(version=1,generation=0,policies={})),auto_reviews=records(root,"AutoReviews"),grants=records(root,"Grants"),claims=records(root,"Claims"),
                worker=load(directory(root)/"Worker.json"),evaluation=load(directory(root)/"Evaluation.json"),gaming=(root.parent.parent/"gaming-mode.gate").exists(),
                publication_authority=False)

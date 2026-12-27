"""Explicit, local ordinary Foundry worker lifecycle; no service or native launch.

The daemon lock is held by the actual worker. Operator generation and durable
token are separate from scheduler mode/claims. A stop is acknowledged only at
a safe stage boundary. A restart requests stop; a second explicit Start is
required after actual process exit and lock release.
"""
import os
from pathlib import Path
import subprocess as sp
import sys
import time
import uuid

import FoundrySchedulerState as S

ROOT=Path(r"D:\UnwrittenLands\Coordination\Integration")
CORE=ROOT.parent.parent/"IntegrationTools"

def path(root):return S.directory(root)/"Lifecycle.json"
def read(root):
    return S.load(path(root),dict(version=1,generation=0,state="stopped",worker=None,token=None,requested_at=None,stopped_at=None,reason="No managed worker recorded",restart_requires_explicit_start=False))
def write(root,r):S.atomic(path(root),r)
def changed(r,**kw):
    r.update(generation=r["generation"]+1,**kw);return r
def valid(r):
    S.require(r["version"]==1 and type(r["generation"]) is int and r["generation"]>=0 and r["state"] in ("stopped","starting","running","stop_requested","stale"),"Invalid lifecycle state")
    return r
def identity():
    import psutil
    return dict(pid=os.getpid(),started=psutil.Process(os.getpid()).create_time())
def process_state(record):
    if record is None:return "absent"
    import psutil
    try:
        S.require(type(record["pid"]) is int and record["pid"]>0 and type(record["started"]) in (float,int) and record["started"]>0,"Invalid process identity")
        p=psutil.Process(record["pid"])
        return "alive" if p.create_time()==record["started"] and p.is_running() and p.status()!=psutil.STATUS_ZOMBIE else "absent"
    except psutil.NoSuchProcess:return "absent"
    except (psutil.AccessDenied,OSError,ValueError,KeyError,TypeError):return "unknown"
def status(root,*,probe=process_state):
    r=valid(read(root));life=probe(r["worker"]);state=r["state"]
    if life=="unknown":effective="unknown"
    elif state=="stopped":effective="stopping" if life=="alive" else "stopped"
    elif state=="starting":effective="starting" if life=="alive" else "stale"
    elif state=="running":effective="running" if life=="alive" else "stale"
    elif state=="stop_requested":effective="stop_requested" if life=="alive" else "stale"
    else:effective="stale"
    return dict(**r,effective=effective,can_start=effective=="stopped",can_stop=effective in ("starting","running","stop_requested","stale"),lock_admission_checked=False,publication_authority=False)
def daemon_free(root):
    try:
        with S.mutex(root,"daemon",wait=0):return True
    except (ValueError,OSError):return False
def no_owned_child(root,probe):
    return all(probe(c.get("child"))=="absent" for c in S.records(root,"Claims").values())
def trusted(root):
    root=Path(root);repo=Path(__file__).resolve().parents[1]
    S.require(os.name=="nt" and root==ROOT and repo==CORE and repo.resolve()==repo and root.resolve()==root,"Worker launch only from installed trusted Core Windows checkout and actual queue")
    reg=S.registry(root)
    S.require(reg["version"]==1 and any(S.valid_routine(r)["enabled"] for r in reg["routines"].values()),"Install an enabled exact trusted routine before worker startup")
    S.validate_control(S.read_control(root))
    def git(*args):return sp.check_output(["git","--no-lazy-fetch",*args],cwd=repo,text=True).strip()
    remote=git("remote","get-url","origin").removesuffix(".git")
    S.require(remote in ("https://github.com/Kgray44/The-Unwritten-Lands","git@github.com:Kgray44/The-Unwritten-Lands") and not git("status","--porcelain"),"Trusted Core checkout must be clean with exact approved origin")
    S.require(S.SHA.fullmatch(git("rev-parse","HEAD")),"Exact installed source revision")
    return repo
def launch(root,repo,token):
    # Only this fixed argv; no submission/configuration-specified commands.
    script=repo/"Tools/FoundryScheduler.py"
    S.require(script.is_file() and script.resolve()==script,"Exact installed scheduler script")
    folder=S.directory(root)/"WorkerLogs";folder.mkdir(parents=True,exist_ok=True)
    S.require(folder.resolve()==folder.absolute(),"Unsafe worker log directory")
    flags=getattr(sp,"CREATE_NO_WINDOW",0)|getattr(sp,"BELOW_NORMAL_PRIORITY_CLASS",0)|getattr(sp,"CREATE_NEW_PROCESS_GROUP",0)
    with (folder/(token+".log")).open("xb") as stream:
        child=sp.Popen([sys.executable,"-B",str(script),"worker","--reviewed-local-host","--lifecycle-token",token],cwd=repo,stdin=sp.DEVNULL,stdout=stream,stderr=sp.STDOUT,creationflags=flags)
        import psutil
        return dict(pid=child.pid,started=psutil.Process(child.pid).create_time())
def start(root,expected_generation,*,trust=trusted,spawn=launch,probe=process_state,free=daemon_free):
    repo=trust(root)
    with S.mutex(root):
        r=valid(read(root))
        S.require(r["generation"]==expected_generation,"Stale worker lifecycle generation")
        S.require(r["state"]=="stopped" and probe(r["worker"])=="absent","Worker is active, starting, stopping or stale; stop/reconcile first")
        S.require(free(root) and no_owned_child(root,probe),"Existing daemon or exact owned child; no duplicate worker")
        token=uuid.uuid4().hex
        changed(r,state="starting",worker=None,token=token,requested_at=time.time(),stopped_at=None,reason="Explicit worker start intent; awaiting actual process acknowledgement",restart_requires_explicit_start=False)
        write(root,r)
        try:
            worker=spawn(root,repo,token)
            S.require(probe(worker)=="alive","Worker process not observed alive after launch")
            changed(r,worker=worker);write(root,r)
        except Exception as exc:
            changed(r,state="stale",reason="Worker launch uncertain or failed: "+str(exc)[:256]);write(root,r)
        return status(root,probe=probe)
def stop(root,expected_generation,*,restart=False,probe=process_state,free=daemon_free):
    with S.mutex(root):
        r=valid(read(root));S.require(r["generation"]==expected_generation,"Stale worker lifecycle generation")
        actual=probe(r["worker"])
        S.require(actual!="unknown","Worker identity uncertain; independent process review required")
        if r["state"]=="stopped" and actual=="absent":
            S.require(free(root) and no_owned_child(root,probe),"Unmanaged daemon or owned process present; no false stopped result")
            if restart and not r["restart_requires_explicit_start"]:
                changed(r,restart_requires_explicit_start=True,reason="Already stopped; explicit Start required to restart");write(root,r)
            return status(root,probe=probe)
        if actual=="absent":
            S.require(free(root) and no_owned_child(root,probe),"Daemon/owned child still present; wait for safe boundary")
            changed(r,state="stopped",token=None,stopped_at=time.time(),reason="No exact managed or owned process; stale intent reconciled without a kill",restart_requires_explicit_start=restart)
        else:
            S.require(r["token"] and r["state"]!="stopped","Worker exiting; wait for actual stop")
            changed(r,state="stop_requested",requested_at=time.time(),reason="Safe stop requested; current native stage finishes in place",restart_requires_explicit_start=restart or r["restart_requires_explicit_start"])
        write(root,r);return status(root,probe=probe)
def enter(root,token,*,me=None,trust=trusted):
    """Called only while the real worker holds the daemon lock."""
    me=me or identity()
    trust(root)
    with S.mutex(root):
        r=valid(read(root))
        if token is None:
            # Explicit foreground legacy worker also registers an actual owner.
            S.require(r["state"]=="stopped" and process_state(r["worker"])=="absent" and no_owned_child(root,process_state),"Existing lifecycle owns worker")
            token=uuid.uuid4().hex
            changed(r,token=token,worker=me,state="running",requested_at=time.time(),stopped_at=None,reason="Explicit foreground managed worker acknowledged",restart_requires_explicit_start=False)
        else:
            S.require(S.ID.fullmatch(token) and r["token"]==token and r["worker"]==me and r["state"] in ("starting","stop_requested"),"Exact launched worker token/PID/start identity required")
            if r["state"]=="starting":changed(r,state="running",reason="Actual worker process acknowledged daemon ownership")
        write(root,r);return token
def should_stop(root,token):
    r=valid(read(root))
    return r["token"]!=token or r["state"]!="running"
def finish(root,token,*,clean,me=None):
    me=me or identity()
    with S.mutex(root):
        r=valid(read(root))
        S.require(r["token"]==token and r["worker"]==me,"Only exact worker can acknowledge its boundary")
        if clean and r["state"]=="stop_requested":
            changed(r,state="stopped",stopped_at=time.time(),reason="Safe stage boundary acknowledged; wait for actual worker process exit")
        else:
            changed(r,state="stale",reason="Worker exited unexpectedly; exact process/claim recovery required")
        write(root,r);return r

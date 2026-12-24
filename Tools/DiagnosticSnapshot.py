"""Fresh revision-keyed native diagnostic source allocation; never delete data.

The package worker must attest its existing exclusive worker lock and D-only
admission. Canonical Source, snapshot.index and private install ledger remain
outside this namespace. Reuse is deliberately limited to a proven retired,
exact reservation that never acquired any source or other diagnostic data.
"""
from __future__ import annotations
from dataclasses import dataclass
from pathlib import Path
import hashlib
import json
import os
import re
import stat
import uuid


def _regular(path: Path, *, directory: bool):
    info=path.lstat()
    if (path.absolute()!=path.resolve(strict=True) or path.is_symlink() or
            getattr(info,"st_file_attributes",0)&getattr(stat,"FILE_ATTRIBUTE_REPARSE_POINT",0x400) or
            (directory and not stat.S_ISDIR(info.st_mode)) or
            (not directory and (not stat.S_ISREG(info.st_mode) or info.st_nlink!=1))):
        raise RuntimeError("Redirected or unsupported diagnostic path: "+str(path))


def _identity(job):
    seq,sha=job.get("id"),job.get("sha")
    if type(seq) is not int or not 1<=seq<=999999999 or not isinstance(sha,str) or not re.fullmatch("[a-f0-9]{40}",sha) or job.get("build_identity") is not True:
        raise ValueError("Exact stamped diagnostic job identity required")
    digest=hashlib.sha256(json.dumps(job,sort_keys=True,separators=(",",":"),allow_nan=False).encode()).hexdigest()
    return {"id":seq,"sha":sha,"job_sha256":digest}


@dataclass(frozen=True)
class Workspace:
    root: Path
    path: Path
    identity: dict
    purpose: str

    @property
    def source(self):return self.path/"Source"
    @property
    def index(self):return self.path/"snapshot.index"
    @property
    def ledger(self):return self.path/"lantern-private-installed.json"
    @property
    def receipt(self):return self.path/"diagnostic.json"

    def validate(self,job,*,status="active"):
        _regular(self.root,directory=True)
        namespace=self.root/"DiagSnap";_regular(namespace,directory=True)
        if self.path.parent!=namespace:raise RuntimeError("Diagnostic escape")
        _regular(self.path,directory=True);_regular(self.source,directory=True)
        _regular(self.receipt,directory=False)
        if self.receipt.stat().st_size>8192:raise RuntimeError("Unbounded diagnostic receipt")
        receipt=json.loads(self.receipt.read_text(encoding="utf8"))
        expected={**_identity(job),"purpose":self.purpose,"workspace":self.path.name,"status":status}
        if self.identity!=_identity(job) or receipt!=expected:
            raise RuntimeError("Diagnostic receipt or job identity changed")
        return receipt

    def empty_reservation(self):
        return set(x.name for x in self.path.iterdir())=={"Source","diagnostic.json"} and not any(self.source.iterdir())


def _write_receipt(workspace,record,*,initial=False):
    # Exclusive fresh staging; never overwrite an unknown file or clean up an
    # interrupted write. A stranded receipt remains visible for review.
    target=workspace.receipt
    if initial:
        with target.open("x",encoding="utf8") as handle:
            json.dump(record,handle,sort_keys=True);handle.flush();os.fsync(handle.fileno())
        return
    _regular(target,directory=False)
    temporary=workspace.path/("receipt-"+uuid.uuid4().hex+".part")
    with temporary.open("x",encoding="utf8") as handle:
        json.dump(record,handle,sort_keys=True);handle.flush();os.fsync(handle.fileno())
    os.replace(temporary,target)


def allocate(root,job,purpose,*,worker_owned,d_only,reuse=None):
    root=Path(root).absolute()
    if worker_owned is not True or d_only is not True or (os.name=="nt" and root.drive.casefold()!="d:"):
        raise RuntimeError("Persistent D-only worker admission required")
    _regular(root,directory=True)
    ident=_identity(job)
    if not isinstance(purpose,str) or not re.fullmatch("[a-z0-9][a-z0-9-]{0,19}",purpose):
        raise ValueError("Bounded diagnostic purpose required")
    namespace=root/"DiagSnap";namespace.mkdir(exist_ok=True);_regular(namespace,directory=True)
    stem=f"{purpose}-{ident['sha'][:12]}-{ident['id']}-"
    if reuse is not None:
        path=Path(reuse).absolute()
        if path.parent!=namespace or not re.fullmatch(re.escape(stem)+"[a-f0-9]{12}",path.name):
            raise RuntimeError("Not the exact managed diagnostic reservation")
        w=Workspace(root,path,ident,purpose)
        prior=w.validate(job,status="retired")
        if not w.empty_reservation():raise RuntimeError("Retired diagnostic contains data; preserve it and allocate fresh")
        _write_receipt(w,{**prior,"status":"active"});w.validate(job)
        return w
    # Never enumerate, mutate or reclaim an unknown prior attempt.
    for _ in range(16):
        path=namespace/(stem+uuid.uuid4().hex[:12])
        try:path.mkdir()
        except FileExistsError:continue
        _regular(path,directory=True)
        w=Workspace(root,path,ident,purpose);w.source.mkdir()
        _write_receipt(w,{**ident,"purpose":purpose,"workspace":path.name,"status":"active"},initial=True)
        w.validate(job)
        return w
    raise RuntimeError("Fresh diagnostic reservation exhausted")


def retire(workspace,job,*,worker_owned,terminal_verified):
    if worker_owned is not True or terminal_verified is not True:
        raise RuntimeError("Exact terminal diagnostic proof required; reservation preserved")
    prior=workspace.validate(job)
    # No deletion. A populated workspace remains preserved and cannot be
    # reused automatically, even if its old process is confirmed stopped.
    _write_receipt(workspace,{**prior,"status":"retired"})
    workspace.validate(job,status="retired")

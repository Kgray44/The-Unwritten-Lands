"""Read-only, complete package snapshot input admission before retention.
Never deletes, installs, checks out or traverses a reparse point. The worker
still performs actual snapshot verification and existing reviewed cleanup.
"""
from pathlib import Path
import hashlib
import os
import re
import subprocess as sp

import Retention

ROOTS=("Source","Shaders","Config","Content/UnwrittenLands","Content/WayfinderViews")


def digest(path):
    h=hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda:stream.read(1<<20),b""):h.update(block)
    return h.hexdigest()


def tracked_inputs(sha):
    if not re.fullmatch(r"[0-9a-f]{40}",sha):raise ValueError("Exact snapshot revision required")
    raw=sp.check_output(["git","ls-tree","-r","--name-only","-z",sha,"--",*ROOTS])
    return set(raw.decode("utf8",errors="strict").strip("\0").split("\0"))-{""}


def review_outfits(source,target,tailor,bound):
    expected=set();issues=[]
    for name,want in bound.items():
        relative=(tailor/name).as_posix();expected.add(relative)
        for base,optional in ((source,False),(target,True)):
            path=base/tailor/name
            try:
                if optional and not path.exists() and not path.is_symlink() and not path.is_junction():
                    if path.resolve()!=path.absolute():raise RuntimeError("Redirected garment ancestry")
                    continue
                Retention.regular(path)
                if not path.is_file() or path.stat().st_size>8*1024**2 or digest(path)!=want:
                    raise RuntimeError("Missing or changed local garment")
            except (OSError,RuntimeError,ValueError) as exc:
                issues.append({"path":str(path),"reason":str(exc)})
    return expected,issues


def inspect(source,expected,cleanup_paths=()):
    """Return every unexpected input, exact path and size, without traversing
    a reparse point or hashing unknown assets. Reviewed cleanup files are
    allowed only by the caller's separate exact ledger validation.
    """
    Retention.regular(source)
    if not source.is_dir():raise RuntimeError("Snapshot source must be a regular directory")
    expected=set(expected);cleanup=set(cleanup_paths);unexpected=[];unsafe=[]
    def issue(path,exc):unsafe.append({"path":str(path),"reason":str(exc)})
    def review(path):
        try:Retention.regular(path);return True
        except (OSError,RuntimeError,ValueError) as exc:issue(path,exc);return False
    for part in ROOTS:
        top=source/part
        if not top.exists() and not top.is_symlink() and not top.is_junction():continue
        if not review(top):continue
        if not top.is_dir():issue(top,"Input root is not a directory");continue
        for base,dirs,files in os.walk(top,topdown=True,followlinks=False,onerror=lambda e:issue(e.filename,e)):
            parent=Path(base)
            dirs[:]=[name for name in dirs if review(parent/name)]
            for name in files:
                path=parent/name
                if not review(path):continue
                relative=path.relative_to(source).as_posix()
                if relative not in expected and relative not in cleanup:
                    unexpected.append({"path":str(path),"relative":relative,"bytes":path.stat().st_size})
    return {"source":str(source),"unexpected":sorted(unexpected,key=lambda x:x["relative"]),"unsafe":sorted(unsafe,key=lambda x:x["path"]),"reviewed_cleanup":sorted(cleanup)}


def admitted(report):
    return not any(report.get(key) for key in ("unexpected","unsafe","outfit_issues","ledger_issues"))
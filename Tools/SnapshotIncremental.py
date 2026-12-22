"""Content-verified snapshot preservation for the D-focused game build.
Keep an already identical regular source or LFS file without changing its
mtime. Never infer equality from timestamp, size alone, branch, or old receipt.
Unknown attributes, modes, reparse points, encodings and filters fall back to
Git checkout. All original unexpected-input and LFS checks remain in Package.
"""
from __future__ import annotations
from pathlib import Path, PurePosixPath
import hashlib
import subprocess as sp
from dataclasses import dataclass
import os

ROOTS=("Source/","Config/","Shaders/","Content/UnwrittenLands/","Content/WayfinderViews/")
ATTRS=(b"filter",b"text",b"eol",b"working-tree-encoding",b"ident")
UNALTERED={b"unset",b"unspecified"}
@dataclass(frozen=True)
class Entry:
    name:bytes
    sha:str
    mode:bytes


def entries(raw):
    for row in raw.split(b"\0"):
        if not row:continue
        info,name=row.split(b"\t",1);mode,sha,stage=info.split(b" ")
        if stage!=b"0":raise RuntimeError("Unmerged snapshot index")
        yield Entry(name,sha.decode("ascii"),mode)


def safe_path(root:Path,name:bytes):
    try:rel=PurePosixPath(name.decode("utf-8"))
    except UnicodeDecodeError:return None
    if rel.is_absolute() or any(p in ("..",".") or ":" in p or "\\" in p for p in rel.parts):return None
    text=rel.as_posix()
    if not text.startswith(ROOTS):return None
    path=root.joinpath(*rel.parts)
    try:
        if path.resolve()!=path or not path.is_file() or path.is_symlink() or getattr(path,"is_junction",lambda:False)():return None
        # Parent reparse points resolve differently. Refuse by identity too.
        parent=path.parent
        while parent!=root:
            if parent.is_symlink() or getattr(parent,"is_junction",lambda:False)():return None
            parent=parent.parent
        return path
    except OSError:return None


def identical(path:Path,expected:str,algorithm:str,*,blob:bool):
    try:
        start=path.stat();h=hashlib.new(algorithm)
        if blob:h.update(f"blob {start.st_size}\0".encode("ascii"))
        total=0
        with path.open("rb") as f:
            while data:=f.read(1024*1024):h.update(data);total+=len(data)
        end=path.stat()
        return total==start.st_size==end.st_size and start.st_mtime_ns==end.st_mtime_ns and h.hexdigest()==expected
    except (ValueError,OSError):return False


def select(root,index,attributes,lfs_digests,object_format,raw_safe):
    changed=[];preserved=[];saved=0
    for e in index:
        path=safe_path(root,e.name) if e.mode in (b"100644",b"100755") else None
        tags=attributes.get(e.name,{})
        if path is None or set(tags)!=set(ATTRS):changed.append(e.name);continue
        digest=lfs_digests.get(e.name)
        if digest and tags[b"filter"]==b"lfs" and all(tags[k] in UNALTERED for k in ATTRS[1:]):
            same=identical(path,digest,"sha256",blob=False)
        elif not digest and raw_safe and all(v in UNALTERED for v in tags.values()):
            same=identical(path,e.sha,object_format,blob=True)
        else:same=False
        if same:
            preserved.append((e,path,digest));saved+=path.stat().st_size
        else:changed.append(e.name)
    return changed,preserved,saved


def checkout(root:Path,env,lfs_digests):
    index=list(entries(sp.check_output(["git","ls-files","--stage","-z"],env=env)))
    paths=b"".join(e.name+b"\0" for e in index)
    raw=sp.check_output(["git","check-attr","--cached","-z",*[a.decode() for a in ATTRS],"--stdin"],input=paths,env=env).split(b"\0")
    if raw[-1]==b"":raw.pop()
    if len(raw)%3:raise RuntimeError("Invalid Git attribute response")
    tags={}
    for i in range(0,len(raw),3):tags.setdefault(raw[i],{})[raw[i+1]]=raw[i+2]
    fmt=sp.check_output(["git","rev-parse","--show-object-format"],text=True).strip()
    crlf=sp.run(["git","config","--get","core.autocrlf"],capture_output=True,text=True)
    # Only explicit false is admitted. All other configurations use Git for raw files.
    changed,preserved,saved=select(root,index,tags,lfs_digests,fmt,crlf.returncode==0 and crlf.stdout.strip().lower()=="false")
    if changed:sp.run(["git","checkout-index","-f","--prefix="+root.as_posix()+"/","-z","--stdin"],input=b"".join(n+b"\0" for n in changed),env=env,check=True)
    for e,path,digest in preserved:
        if safe_path(root,e.name)!=path or not identical(path,digest or e.sha,"sha256" if digest else fmt,blob=not digest):raise RuntimeError("Snapshot changed while verifying preserved content")
    print(f"Snapshot: preserved {len(preserved)} exact files ({saved} bytes); checked out {len(changed)} changed/other files",flush=True)
    return len(preserved),len(changed),saved

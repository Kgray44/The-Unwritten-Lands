"""Audit the initial Windward authoring receipt against the staged native art.

A deliberate re-authoring can change the reference counts. Report differences,
never overwrite the artist's files. This uses the Git index and needs LFS.
"""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"Tools"/"Landscape"))
import Bloom
import Flora
from Flora import NAMES

LIBRARY = "Content/UnwrittenLands/Landscape"
NATIVE = re.compile(r"LANDSCAPE native mesh=(\w+) lod=(\d+) triangles=(\d+) vertices=(\d+)")


def audit(log,flowers=False):
    tag="LANDSCAPE alternate blooms PASS" if flowers else "LANDSCAPE author PASS"
    if log.count(tag)!=1 or any(
            err in log.lower() for err in ("failed to compile material","logpython: error","fatal error:",
                                            "ensure condition failed","genesis_review yield")):
        raise ValueError("Unclean editor run")
    names=set(NAMES)
    if flowers:
        names=names.difference(Bloom.SLOTS.values()).union(Bloom.SLOTS)
    levels={(name,k) for name in names for k in range(len(
        Bloom.LEVELS if name in Bloom.SLOTS else Flora.lod_sizes(name)))}
    data=NATIVE.findall(log)
    if len(data)!=len(levels) or {(name,int(k)) for name,k,_,_ in data}!=levels:
        raise ValueError("unexpected detail levels")
    for name,k,faces,verts in data:
        source=len((Bloom if name in Bloom.SLOTS else Flora).model(name,int(k)).faces)
        if int(faces)!=source or int(verts)<3:
            raise ValueError(f"{name} LOD{k} expected {source} triangles, got {faces} with {verts} vertices")
    print(len(NAMES),"meshes",len(data),"native detail levels matched the source triangle counts")


def index(flowers=False):
    names={"SM_"+name for name in NAMES}|{"M_Woodland","M_LittoralBeds","DA_WindwardPlanting"}
    additions={"SM_"+key for key in Bloom.SLOTS}|{"DA_MeadowBloom"}
    if flowers:
        names.update(additions)
    files={f"{LIBRARY}/{name}.uasset" for name in names}
    paths=subprocess.check_output(["git","ls-files","--",LIBRARY],cwd=ROOT,text=True)
    staged=set(paths.splitlines())
    if not flowers:
        # Preserve the independent original receipt when the whole new
        # optional palette is also present in the worktree.
        extra={f"{LIBRARY}/{name}.uasset" for name in additions}
        if extra<=staged:
            staged-=extra
    if staged!=files:
        raise ValueError("Unexpected library contents. Check before committing.")
    summary=hashlib.sha256()
    original=hashlib.sha256()
    total=0
    for path in sorted(files):
        ptr=subprocess.check_output(["git","show",":"+path],cwd=ROOT,text=True)
        size=(ROOT/path).stat().st_size
        with (ROOT/path).open("rb") as src:
            if src.read(4)!=b"\xc1\x83\x2a\x9e":
                raise ValueError(f"{path} missing Unreal package signature")
            src.seek(0)
            digest=hashlib.file_digest(src,"sha256").hexdigest()
        if ptr.splitlines()!=["version https://git-lfs.github.com/spec/v1","oid sha256:"+digest,"size "+str(size)]:
            raise ValueError(f"{path} differs from staged LFS pointer")
        summary.update(f"{path} {digest}\n".encode())
        if Path(path).stem not in additions:
            original.update(f"{path} {digest}\n".encode())
        total+=size
    if flowers and original.hexdigest()!="4835d58be9b0048c35e6ebf598179d66fce5fa1260c4fe0b4da61fcf84690e3f":
        raise ValueError("Original 27 files differ from reviewed art")
    print(len(files),"LFS assets",total,"bytes, path and digest manifest SHA256",summary.hexdigest())


if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("authorlog",type=Path)
    ap.add_argument("--flowers",action="store_true")
    args=ap.parse_args()
    audit(args.authorlog.read_text(encoding="utf-8-sig",errors="replace"),args.flowers)
    index(args.flowers)

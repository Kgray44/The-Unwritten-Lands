"""Git-exact source/include closure for independent Studio native clones.

Conservative literal quote-include resolution (including inactive #if branches).
No untracked, symlink, external filesystem or generated input is admitted.
System/module search-path includes remain UBT's responsibility; explicit
relative and repo-root Tests paths must resolve exactly in the tracked tree.
"""
from __future__ import annotations
import hashlib,json,posixpath,re,subprocess
from pathlib import Path,PurePosixPath
NATIVE_ROOTS=("Source","Config","Shaders")
NATIVE_EXT={".h",".hh",".hpp",".hxx",".inl",".inc",".ipp",".cpp",".cc",".cxx",".c",".usf",".ush",".isph",".ispc",".ixx"}
INCLUDE=re.compile(rb'^\s*#\s*include\s*"([^"\r\n]+)"',re.M)
COMMENTS=re.compile(rb'/\*.*?\*/|//[^\r\n]*|"(?:[^"\\]|\\.)*"|\'(?:[^\'\\]|\\.)*\'',re.S)
class ClosureError(RuntimeError):pass

def require(ok,message):
    if not ok:raise ClosureError(message)
def git(repo,*args):
    return subprocess.check_output(["git","-C",str(repo),*args])
def tree(repo,commit):
    require(re.fullmatch(r"[0-9a-f]{40}",commit) is not None,"Exact 40-digit source commit required")
    result={}
    for row in git(repo,"ls-tree","-r","-z",commit).split(b"\0"):
        if not row:continue
        info,path=row.split(b"\t",1);mode,kind,blob=info.decode("ascii").split()
        name=path.decode("utf8");pure=PurePosixPath(name)
        require(not pure.is_absolute() and ".." not in pure.parts and "\\" not in name and ":" not in name and name not in result,"Invalid tracked path: "+name)
        result[name]=(mode,kind,blob)
    return result
def regular_entry(entries,name):
    e=entries.get(name)
    require(e is not None and e[0] in ("100644","100755") and e[1]=="blob","Missing/nonregular tracked include: "+name)
    return e
def read_blobs(repo,entries,names):
    """One bounded local cat-file batch instead of one process per source."""
    pairs=[(n,regular_entry(entries,n)[2]) for n in names]
    if not pairs:return {}
    raw=subprocess.run(["git","-C",str(repo),"cat-file","--batch"],
        input=("".join(b+"\n" for _,b in pairs)).encode("ascii"),stdout=subprocess.PIPE,check=True).stdout
    off=0;result={}
    for name,blob in pairs:
        end=raw.find(b"\n",off);require(end>=0,"Truncated Git blob header")
        parts=raw[off:end].decode("ascii").split();require(len(parts)==3 and parts[:2]==[blob,"blob"] and parts[2].isdigit(),"Unexpected Git object: "+name)
        size=int(parts[2]);start=end+1;end=start+size
        require(end<len(raw) and raw[end:end+1]==b"\n","Truncated Git blob: "+name)
        data=raw[start:end]
        require(hashlib.sha1(f"blob {size}\0".encode()+data).hexdigest()==blob,"Git blob identity mismatch: "+name)
        result[name]=data;off=end+1
    require(off==len(raw),"Unexpected trailing Git batch data")
    return result
def strip_comments(data):
    # Leave strings intact, replace comment bytes preserving newlines so
    # multiline comments cannot masquerade as preprocessor directives.
    def replace(m):
        x=m.group(0)
        return bytes(c if c in (10,13) else 32 for c in x) if x.startswith((b"//",b"/*")) else x
    return COMMENTS.sub(replace,data.replace(b"\\\r\n",b"").replace(b"\\\n",b""))
def include_targets(name,data,entries):
    for raw in INCLUDE.findall(strip_comments(data)):
        text=raw.decode("utf8").replace("\\","/")
        pure=PurePosixPath(text)
        # Unreal shader virtual include root, not a filesystem path.
        if PurePosixPath(name).suffix.lower() in {".usf",".ush"} and text.startswith("/Engine/") and ".." not in pure.parts:continue
        if pure.is_absolute() or ":" in text:raise ClosureError(f"{name}: absolute include refused: {text}")
        explicit_relative=any(x==".." for x in pure.parts) or text.startswith("./")
        direct_root=text.startswith(("Tests/","Source/","Shaders/"))
        candidate=posixpath.normpath(posixpath.join(posixpath.dirname(name),text))
        if candidate==".." or candidate.startswith("../"):
            raise ClosureError(f"{name}: relative include escapes repository: {text}")
        # Native driver independently creates and verifies this generated
        # build-stamp header before UBT, never copy an old Intermediate.
        if name=="Source/UnwrittenLands/RunningBuild.h" and candidate=="Intermediate/GenesisBuild.h":continue
        if candidate in entries:
            regular_entry(entries,candidate);yield candidate
        elif direct_root and text in entries:
            regular_entry(entries,text);yield text
        elif direct_root or (explicit_relative and
             (PurePosixPath(name).parts[0]=="Tests" or PurePosixPath(candidate).parts[0] not in NATIVE_ROOTS)):
            raise ClosureError(f"{name}: explicit tracked external include missing: {text} -> {candidate}")
        # A native orphan header may contain obsolete internal relative
        # includes (e.g. private-only overlay). All tracked native inputs
        # remain selected; UBT owns active internal include correctness.
        # Unqualified UE/module/generated search-path includes are not
        # inferred. UBT resolves them; this guard checks tracked direct paths.
def plan(repo,commit):
    entries=tree(repo,commit)
    native={n for n in entries if PurePosixPath(n).parts[0] in NATIVE_ROOTS and n!="Config/DefaultEngine.ini"}
    require(native,"Empty native source closure")
    for n in native:regular_entry(entries,n)
    frontier=sorted(n for n in native if PurePosixPath(n).suffix.lower() in NATIVE_EXT)
    seen=set();external=set();edges=[]
    while frontier:
        batch=[n for n in frontier if n not in seen];frontier=[]
        seen.update(batch)
        for n,data in read_blobs(repo,entries,batch).items():
            for dst in include_targets(n,data,entries):
                if dst not in native:
                    external.add(dst);edges.append((n,dst))
                    require(PurePosixPath(dst).parts[0]=="Tests" and PurePosixPath(dst).suffix.lower() in NATIVE_EXT,
                            f"Unexpected external native include outside tracked Tests headers: {n} -> {dst}")
                if dst not in seen:frontier.append(dst)
        frontier=sorted(set(frontier))
    external_rows=[{"path":n,"git_blob_sha1":regular_entry(entries,n)[2]} for n in sorted(external)]
    return {"source":commit,"native_source_count":len(native),"external":external_rows,
            "external_edges":[list(x) for x in sorted(set(edges))],"source_paths":sorted(native|external)}
def verify_external(repo,commit,work,regular,closure=None):
    closure=closure or plan(repo,commit)
    require(closure["source"]==commit,"Wrong closure source")
    observed={}
    for row in closure["external"]:
        name=row["path"];target=regular(work,work.joinpath(*PurePosixPath(name).parts))
        data=target.read_bytes();h=hashlib.sha1(f"blob {len(data)}\0".encode()+data).hexdigest()
        require(h==row["git_blob_sha1"],"Native external include differs from exact Git: "+name)
        observed[name]=h
    return {"source":commit,"external_count":len(observed),"external_tree_sha256":hashlib.sha256(json.dumps(observed,sort_keys=True,separators=(",",":")).encode()).hexdigest(),"external":observed}

if __name__=="__main__":
    import argparse
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("repo",type=Path);p.add_argument("commit");a=p.parse_args()
    print(json.dumps(plan(a.repo,a.commit),indent=2))

"""Exact specialist portable Beam adapter. No Unreal or publication."""
import hashlib
import json
import os
import posixpath
from pathlib import Path
import re
import shutil
import subprocess as sp
import sys
import uuid
import Foundry as F
import FoundrySchedulerState as S

KIND="foundry_portable_beam_v1"
CASE="PreparedBeam"
PROFILE="portable-beam-v1"
COMPATIBILITY="Portable offline only"
HERE=Path(__file__).resolve().parents[1]
QM="Source/UnwrittenLands/Quartermaster/"
TEST="Tests/Foundry/"

def specialist(r):
    return r.get("kind")==KIND

def validate_routine(r):
    S.require(set(r)=={"kind","reviewed_source","id","baseline","profile","assets","cases","max_batch","enabled","compatibility"},"Exact portable schema")
    S.require(type(r["reviewed_source"]) is str and S.SHA.fullmatch(r["reviewed_source"]) and r["reviewed_source"]!=r["baseline"],"Explicit reviewed source required")
    S.require(r["profile"]==PROFILE and r["assets"]==[] and r["cases"]==[CASE] and r["compatibility"]==COMPATIBILITY and type(r["max_batch"]) is int and r["max_batch"]==1,"Exact singleton portable Beam routine")
    return r

def validate_pending(row,r):
    S.require(row["base"]==r["baseline"] and row["commit"]==r["reviewed_source"] and row["depends"]==[] and row["tests"]==[CASE] and row["assets"]==[],"Portable routine requires exact reviewed singleton")
    S.require(all(f.startswith(QM) and f.endswith(".h") or f in (TEST+"Beam.cpp",TEST+"CMakeLists.txt",TEST+"RunBeam.py") for f in row["files"]),"Only reviewed Beam source closure")

def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def proof(root,repo,c):
    S.require(specialist(c["routine"]) and len(c["ids"])==len(c["accepted"])==1,"Exact complete singleton")
    S.validate_frozen(root,c,S.load(root/"Active"/c["batch"]/"batch.json"))
    rev=c["combined"];r=c["routine"]
    S.require(F.git("rev-parse","refs/foundry/"+c["batch"],cwd=repo)==rev,"Frozen ref differs")
    tree=F.git("rev-parse",rev+"^{tree}",cwd=repo)
    S.require(tree==F.git("rev-parse",r["reviewed_source"]+"^{tree}",cwd=repo),"Frozen tree differs from explicitly reviewed tree")
    return digest(root/"Active"/c["batch"]/"batch.json")

def folder(root,c):
    S.require(S.ID.fullmatch(c["batch"]),"Exact portable batch path")
    path=root/"PortableResults"/c["batch"]
    S.require(path.resolve()==path.absolute(),"Refuse redirected portable result directory")
    return path

def sessions(root,c):
    d=folder(root,c)
    return {p.name for p in d.iterdir() if p.is_dir()} if d.exists() else set()

def snapshot(repo,rev,d):
    # Git blobs only: no checkout hooks, symlinks, arbitrary candidate scripts or assets.
    paths=[TEST+"Beam.cpp"]
    hashes={};total=0
    while paths:
        name=paths.pop()
        if name in hashes:continue
        S.require(len(hashes)<256 and (name==TEST+"Beam.cpp" or name.startswith(QM) and name.endswith(".h")),"Bounded exact portable header closure")
        S.require(re.fullmatch(r"[A-Za-z0-9_/.-]+",name) and ".." not in Path(name).parts,"Unsafe portable path")
        meta,sep,path=F.git("ls-tree",rev,"--",name,cwd=repo).partition("\t")
        mode,kind,oid=meta.split()
        S.require(sep and path==name and mode=="100644" and kind=="blob","Regular exact portable source")
        size=int(F.git("cat-file","-s",oid,cwd=repo));total+=size
        S.require(total<=16<<20,"Bounded portable source size")
        raw=sp.check_output(["git","--no-lazy-fetch","cat-file","blob",oid],cwd=repo)
        S.require(len(raw)==size and b"\0" not in raw and not raw.startswith(b"version https://git-lfs"),"Exact text source")
        p=d/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw)
        hashes[name]=digest(p)
        for include in re.findall(r'^\s*#\s*include\s*"([^"]+)"',raw.decode("utf8"),re.M):
            dep=posixpath.normpath(posixpath.join(posixpath.dirname(name),include))
            S.require(dep.startswith(QM) and dep.endswith(".h"),"Portable dependency outside reviewed Quartermaster header domain")
            paths.append(dep)
    # Build policy and orchestration come from installed trusted worker, not metadata.
    trusted_runner=HERE/TEST/"RunBeam.py"
    S.require(trusted_runner.is_file() and trusted_runner.resolve()==trusted_runner.absolute(),"Trusted Beam suite unavailable")
    S.require(sp.check_output(["git","--no-lazy-fetch","show",rev+":"+TEST+"RunBeam.py"],cwd=repo)==trusted_runner.read_bytes().replace(b"\r\n",b"\n"),"Reviewed runner differs from installed suite")
    cm=HERE/TEST/"CMakeLists.txt"
    S.require(cm.is_file() and cm.resolve()==cm.absolute(),"Trusted CMake file unavailable")
    S.require(sp.check_output(["git","--no-lazy-fetch","show",rev+":"+TEST+"CMakeLists.txt"],cwd=repo)==cm.read_bytes().replace(b"\r\n",b"\n"),"Reviewed CMake differs from trusted build policy")
    (d/TEST/"CMakeLists.txt").write_bytes(cm.read_bytes())
    hashes[TEST+"CMakeLists.txt"]=digest(d/TEST/"CMakeLists.txt")
    return hashes

def verify_result(q,claim,expected):
    S.require(q["claim"]==claim["id"] and q["batch"]==claim["batch"] and q["combined"]==claim["combined"] and q["source_proof"]==expected and q["kind"]==KIND and q["publication_authority"] is False and q["native_executed"] is False,"Exact portable receipt identity")
    S.require(q["complete"] is True and q["revision"]==claim["combined"] and re.fullmatch("[a-f0-9]{64}",q["binary"]),"Portable terminal incomplete")
    runs=q["processes"]
    S.require(type(runs) is list and len(runs)==12 and len(q["comparisons"])==2 and len(q["profiles"])==4,"Exact Beam grouped, separate, fresh read and two negative controls")
    expected_runs={}
    for i,order in enumerate((["fault","write"],["write","fault"])):
        expected_runs["grouped"+str(i)]=[order,["read"]]
        expected_runs["separate"+str(i)]=[[x] for x in order]+[["read"]]
    for name,expected_cases in expected_runs.items():
        rows=[x for x in runs if x["profile"]==name]
        S.require([x["cases"] for x in rows]==expected_cases and all(type(x["exit"]) is int and x["exit"]==0 and not x["error"] and [line.split()[0] for line in x["observations"]]==x["cases"] for x in rows),"Exact positive case sequence")
        writer=next(x for x in rows if "write" in x["cases"])
        reader=rows[-1]
        S.require(type(writer["pid"]) is int and type(reader["pid"]) is int and writer["pid"]!=reader["pid"] and reader["started_ns"]>writer["started_ns"],"Fresh portable reader")
    for name,error in (("damaged","receipt.bin"),("stale","delivery chain broken")):
        rows=[x for x in runs if x["profile"]==name]
        S.require(len(rows)==1 and rows[0]["cases"]==["read"] and type(rows[0]["exit"]) is int and rows[0]["exit"]==1 and rows[0]["error"]==error and rows[0]["observations"]==[],"Exact negative control")
    S.require(set(q["profiles"])==set(expected_runs) and all(len(v)==7 and v==q["profiles"]["grouped0"] for v in q["profiles"].values()),"Exact cross-order custody")
    return True

def results(root,c,before):
    fresh=sessions(root,c)-set(before)
    if not fresh:return dict(complete=False,per_submission={},evidence=[])
    S.require(len(fresh)==1,"Ambiguous portable result")
    sid=next(iter(fresh));S.require(S.ID.fullmatch(sid),"Invalid portable result identity")
    p=folder(root,c)/sid/"result.json";q=S.load(p)
    if not q or not q.get("complete"):return dict(complete=False,per_submission={},evidence=[])
    S.require(proof(root,HERE,c)==c["build_proof_sha256"],"Frozen portable source proof changed")
    verify_result(q,c,c["build_proof_sha256"])
    for name,records in q["profiles"].items():
        d=p.parent/name
        S.require(d.resolve()==d.absolute() and {x.name for x in d.iterdir()}==set(records),"Actual portable custody roster")
        S.require(all(x.is_file() and not x.is_symlink() and digest(x)==records[x.name] for x in d.iterdir()),"Actual portable custody bytes changed")
    exe=p.parent/"build"/"Release"/"FoundryBeam.exe"
    S.require(exe.is_file() and exe.resolve()==exe.absolute() and digest(exe)==q["binary"],"Actual portable binary fingerprint")
    return dict(complete=True,per_submission={c["ids"][0]:dict(outcome="pass",tests={CASE:{"outcome":"pass","kind":"portable","native":"not_run"}})},evidence=[dict(path=str(p),sha256=digest(p))])

def execute(claim_id,sid):
    # Only launched by the fixed scheduler through existing host worker lease.
    from UnrealLease import gaming_requested
    signal=os.environ.get("UNWRITTEN_REVIEW_YIELD")
    S.require(signal and S.ID.fullmatch(claim_id) and S.ID.fullmatch(sid),"Existing worker lease and exact IDs")
    root=F.ROOT;c=S.load(S.claim_path(root,claim_id))
    S.require(c["state"]=="running" and c["stage"]=="test","Exact running portable claim")
    source_proof=proof(root,HERE,c)
    S.require(source_proof==c["build_proof_sha256"],"Portable frozen source changed")
    if gaming_requested() or Path(signal).exists():return 75
    out=folder(root,c)/sid;out.mkdir(parents=True)
    src=out/"source";src.mkdir()
    result=dict(kind=KIND,claim=claim_id,batch=c["batch"],combined=c["combined"],source_proof=source_proof,publication_authority=False,native_executed=False,revision=c["combined"],profiles={},processes=[],comparisons=[],complete=False)
    try:
        result["source_sha256"]=snapshot(HERE,c["combined"],src)
        env=dict(os.environ,TEMP=str(out),TMP=str(out))
        def check_yield():
            if gaming_requested() or Path(signal).exists():raise InterruptedError("Owner/lease")
        def command(args):
            check_yield()
            sp.run(args,cwd=src,env=env,check=True) # Opaque compiler phase drains under lease; do not orphan its descendants.
        build=out/"build"
        command(["cmake","-S",str(src/TEST),"-B",str(build),"-DBEAM_REVISION="+c["combined"]])
        command(["cmake","--build",str(build),"--config","Release","--target","FoundryBeam","--parallel","1"])
        exe=build/"Release"/"FoundryBeam.exe";result["binary"]=digest(exe)
        # Reuse the trusted Beam runner's real source suite, not a negotiated result.
        import importlib.util
        spec=importlib.util.spec_from_file_location("TrustedBeam",HERE/TEST/"RunBeam.py")
        beam=importlib.util.module_from_spec(spec);spec.loader.exec_module(beam)
        for n,order in enumerate((["fault","write"],["write","fault"])):
            times={}
            for grouped in (bool(n),not n):
                check_yield();name="grouped" if grouped else "separate"
                times[name]=beam.pair(exe,out/(name+str(n)),order,grouped,result)
            times["saved_ms"]=times["separate"]-times["grouped"];result["comparisons"].append(times)
        damaged=out/"damaged";shutil.copytree(out/"grouped0",damaged)
        p=damaged/"receipt.bin";p.write_bytes(p.read_bytes()[:-1])
        check_yield();beam.launch(exe,damaged,["read"],result,rejection="receipt.bin")
        stale=out/"stale";shutil.copytree(out/"grouped0",stale);shutil.copyfile(stale/"delivered.bin",stale/"site.bin")
        check_yield();beam.launch(exe,stale,["read"],result,rejection="delivery chain broken")
        check_yield();result["complete"]=True
        try:verify_result(result,c,source_proof)
        except Exception:
            result["complete"]=False
            raise
        return 0
    except InterruptedError:return 75
    finally:F.write(out/"result.json",result)

if __name__=="__main__":
    if len(sys.argv)==4 and sys.argv[1]=="execute":sys.exit(execute(sys.argv[2],sys.argv[3]))
    raise SystemExit("Fixed scheduler route only")

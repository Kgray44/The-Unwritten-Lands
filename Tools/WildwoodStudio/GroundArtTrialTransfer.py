"""Transfer actual private CC0 ground-art package closure additively, after real fresh proof.
Read-only planning is default. No native, no publication, no release, no existing overwrite.
"""
import argparse,hashlib,json,os,re,shutil,sys
from pathlib import Path,PurePosixPath
from GroundArtSource import MANIFEST,FBX,MPC_SHA,NATIVE_ROOT,ROLES,sha,load
ROOT=Path(r"D:\UnwrittenLands")
REPO=Path(__file__).resolve().parents[2]
FOLDER=PurePosixPath("Content/Foundry/StudioGroundArtCC0")
MPC="Content/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.uasset"
STATUS="FRESH_NATIVE_ASSET_GRAPH_VERIFIED_PENDING_RENDER"
SUFFIXES={".uasset",".uexp",".ubulk",".uptnl"}
AUTHOR_TOKEN="STUDIO_GROUND_ART_AUTHOR COMPLETE meshes=13 materials=3 textures=9"
FRESH_TOKEN="STUDIO_GROUND_ART_FRESH VERIFIED meshes=13 materials=3 textures=9"
def expect(ok,reason):
    if not ok:raise RuntimeError(reason)
def exact(path):
    expect(path.is_absolute() and path.resolve()==path and path.is_file() and not path.is_symlink(),"Non-exact regular input: "+str(path))
    return path
def exact_hash(path,digest):
    expect(re.fullmatch(r"[a-f0-9]{64}",digest) is not None,"Invalid explicit SHA256")
    expect(sha(exact(path))==digest,"Exact input SHA mismatch: "+str(path))
def local_package(name):
    p=PurePosixPath(name)
    expect(name==p.as_posix() and not p.is_absolute() and ".." not in p.parts and p.is_relative_to(FOLDER) and p.suffix in SUFFIXES and re.fullmatch(r"[A-Za-z0-9_/.-]+",name),"Invalid native package: "+name)
    return p
def inspect_result(result,result_sha,author_log,fresh_log,author_source):
    exact_hash(result,result_sha);actual=load(result)
    expect(re.fullmatch(r"[a-f0-9]{40}",author_source) is not None and actual["source"]==author_source,"Exact authored source required")
    expect(actual["status"]==STATUS and actual["publication_authority"] is False and actual["release_eligible"] is False and actual["actual_rendered_motion"]=="NOT_RUN" and actual["new_assets_only"] is True,"Fresh native result is not successful exact asset-only closure")
    expect(actual["manifest"]==MANIFEST,"Different licensed source manifest")
    for key,log,token in (("author",author_log,AUTHOR_TOKEN),("fresh",fresh_log,FRESH_TOKEN)):
        expect(actual[key]["exit"]==0,"Native process failed")
        exact_hash(log,actual[key]["log_sha256"])
        text=log.read_text(encoding="utf-8-sig",errors="replace")
        expect(token in text and f"STUDIO_GROUND_ART_FULL_EDITOR_SUBSYSTEM_ADMITTED {key}" in text and text.count("STUDIO_GROUND_ART_MESH_READ ")==13 and not any(bad in text for bad in ("Fatal error","Traceback (most recent call last)")),"Actual full-editor native log failed")
    stage=Path(actual["stage"])
    expect(stage.parent==ROOT and stage.name.startswith("StudioGroundArtNativeAuthor-") and stage.resolve()==stage and stage.is_dir(),"Foreign source stage")
    author=stage/"Saved/GroundArtAuthor.json";fresh=stage/"Saved/GroundArtFresh.json"
    exact_hash(author,actual["author_receipt_sha256"]);exact_hash(fresh,actual["fresh_receipt_sha256"])
    a=load(author);f=load(fresh)
    expect(a["status"]=="AUTHORED_NATIVE_PENDING_FRESH" and f["status"]==STATUS and f["author_sha256"]==actual["author_receipt_sha256"],"Independent author/fresh receipt chain differs")
    expect(a["source_manifest_sha256"]==f["source_manifest_sha256"]==MANIFEST and a["source_fbx_sha256"]==f["source_fbx_sha256"]==FBX,"Source identity differs")
    expect(a["publication_authority"] is False and f["publication_authority"] is False and f["release_eligible"] is False and f["runtime_visual_motion_contact"]=="NOT_RUN","Incorrect asset-only authority")
    expect(a["files"]==f["files"]==actual["files"] and f["rows"]==actual["native_rows"],"Different native closure")
    expect(len(a["rows"])==len(f["rows"])==13 and set(f["materials"])==set(ROLES),"Missing real source variants")
    expect(f["MPC_sha256"]==MPC_SHA,"Different existing root wind owner")
    prior={(q["id"],q["source"]["node"]):q for q in a["rows"]}
    expect(len(prior)==13,"Duplicate authored source identity")
    for row in f["rows"]:
        old=prior.pop((row["id"],row["source"]["node"]))
        sections=row["lod0_sections"]
        expect(sections and sections==old["lod0_sections"] and all(q["section"]==i and 0<=q["material_slot"]<row["material_slots"] for i,q in enumerate(sections)),"Actual LOD section/material readback mismatch")
    expect(not prior,"Missing fresh source section proof")
    rows={}
    for row in actual["files"]:
        rel=local_package(row["package"]);name=rel.as_posix()
        expect(name not in rows and isinstance(row["bytes"],int) and row["bytes"]>0,"Duplicate or empty package")
        path=stage.joinpath(*rel.parts);exact_hash(path,row["sha256"]);expect(path.stat().st_size==row["bytes"],"Source size changed")
        rows[name]=row
    expect(len([n for n in rows if n.endswith(".uasset")])==25,"Missing original 13 meshes, three materials or nine textures")
    physical={p.relative_to(stage).as_posix() for p in stage.joinpath(*FOLDER.parts).rglob("*") if p.is_file()}
    expect(physical==set(rows),"Unexpected native files in source namespace")
    exact_hash(stage/MPC,MPC_SHA)
    expected_packages={"/Game/"+PurePosixPath(n).relative_to("Content").with_suffix("").as_posix() for n in rows if n.endswith(".uasset")}
    expected_packages.add("/Game/"+PurePosixPath(MPC).relative_to("Content").with_suffix("").as_posix())
    expect(set(f["dependency_edges"])==expected_packages,"Native dependency closure changed")
    for package,deps in f["dependency_edges"].items():
        for dep in deps:
            if dep.startswith("/Game/"):expect(dep in expected_packages,"External private Game dependency")
            else:expect(dep.startswith(("/Script/","/Engine/")) or dep=="/Interchange/Pipelines/DefaultTexturePipeline","Unexpected external dependency "+dep)
    return stage,a,f,actual,rows
def old_seals(target,copy_sha):
    # Existing independent native copy; no changes to Solos, release, source,
    # renderer, old art, saved journals, or owner receipt chain.
    copy=target.parent
    expect(copy.parent==ROOT/"WildwoodStudioRuntime" and target.name=="Project" and copy.resolve()==copy and target.resolve()==target,"Only independent private Studio runtime accepted")
    recpath=copy/"studio-copy.json";exact_hash(recpath,copy_sha);rec=load(recpath)
    expect(Path(rec["project"])==target and rec["package_built"] is False and rec["saved_journey_authority"] is False,"Target is not isolated")
    for rel,field in (("UnwrittenLands.uproject","project_sha256"),("Config/DefaultEngine.ini","private_renderer_sha256")):exact_hash(target/rel,rec[field])
    exact_hash(target/MPC,MPC_SHA)
    seals={}
    for path in sorted(copy.glob("*.json")):
        exact(path);seals[path.name]=sha(path)
    index=copy/"snapshot.index";seals[index.name]=sha(exact(index))
    return rec,seals
def full_content(root):
    folder=root/"Content";result={}
    for path in sorted(folder.rglob("*")):
        if not path.is_file():continue
        exact(path);expect(not any(q.is_symlink() for q in path.parents if q.is_relative_to(root)),"Redirected existing content")
        result[path.relative_to(root).as_posix()]={"bytes":path.stat().st_size,"sha256":sha(path)}
    return result
def guard(P,N):
    expect(P.D_ONLY and P.ROOT==ROOT and not P.playing() and not N.foreign_native() and not P.ACTIVE.exists() and not P.PENDING.exists(),"User/native/canonical worker active")
    expect(not (ROOT/"gaming-mode.gate").exists(),"Gaming mode active")
    P.preflight()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    for x in ("result","author-log","fresh-log","target","review"):
        p.add_argument("--"+x,required=True,type=Path)
    for x in ("result-sha","author-source","copy-sha","review-sha"):
        p.add_argument("--"+x,required=True)
    p.add_argument("--owner-coordinated-transfer",action="store_true")
    a=p.parse_args()
    for path in (a.result,a.author_log,a.fresh_log,a.review):expect(path.parent==ROOT/"Evidence","Evidence must be local isolated root")
    exact_hash(a.review,a.review_sha);review=load(a.review)
    stage,author,fresh,actual,rows=inspect_result(a.result,a.result_sha,a.author_log,a.fresh_log,a.author_source)
    expect(review["approved_for_private_native_trial"] is True and review["native_result_sha256"]==a.result_sha and review["author_sha256"]==actual["author_receipt_sha256"] and review["fresh_sha256"]==actual["fresh_receipt_sha256"] and review["approved_destination_stage"]==str(a.target) and review["target_copy_sha256"]==a.copy_sha and re.fullmatch(r"[a-z0-9-]{1,24}",review["approved_trial_attempt"]),"Explicit exact isolated transfer/trial review mismatch")
    rec,prior=old_seals(a.target,a.copy_sha)
    dest=a.target.joinpath(*FOLDER.parts);pending=a.target.parent/("GroundArtAdditivePending-"+a.result_sha[:12])
    receipt=a.target.parent/("ground-art-transfer-"+a.result_sha[:12]+".json")
    expect(not any(x.exists() for x in (dest,pending,receipt)) and dest.resolve()==dest and pending.resolve()==pending,"Fresh additive namespace required")
    print(f"READ_ONLY_READY packages={len(rows)} bytes={sum(r['bytes'] for r in rows.values())} target={a.target}")
    if not a.owner_coordinated_transfer:return
    os.environ["UNWRITTEN_D_BUILD"]="1";os.environ["PYTHONDONTWRITEBYTECODE"]="1"
    sys.path.insert(0,str(REPO/"Tools"));import Package as P,StudioNative as N,StudioProject as S
    with P.lock("worker"):
        guard(P,N)
        expect(old_seals(a.target,a.copy_sha)==(rec,prior),"Original owner seals changed after review")
        expect(S.source_identity(rec["source"],a.target)==rec["source_tree_sha256"],"Old exact native source tree changed")
        # Hash all old actual content before and after, including existing related
        # material closures, not only the package being added.
        old=full_content(a.target)
        expect(shutil.disk_usage(a.target).free>30*1024**3+sum(r["bytes"] for r in rows.values()),"Insufficient D: safety space")
        pending.mkdir()
        for name,row in rows.items():
            rel=PurePosixPath(name).relative_to(FOLDER)
            src=stage/name;dst=pending.joinpath(*rel.parts)
            dst.parent.mkdir(parents=True,exist_ok=True)
            with exact(src).open("rb") as inp,dst.open("xb") as out:
                shutil.copyfileobj(inp,out);out.flush();os.fsync(out.fileno())
            exact_hash(dst,row["sha256"]);expect(dst.stat().st_size==row["bytes"],"Copied size changed")
        guard(P,N)
        expect(old_seals(a.target,a.copy_sha)==(rec,prior) and not dest.exists(),"Original target ownership changed")
        # One same-volume rename commits the complete, exclusive namespace.
        # On interruption retain pending exact evidence; never auto-delete.
        pending.rename(dest)
        after=full_content(a.target)
        expect(set(after)-set(old)==set(rows) and all(after[k]==v for k,v in old.items()),"Original content changed")
        for name,row in rows.items():
            expect(after[name]=={"bytes":row["bytes"],"sha256":row["sha256"]},"New actual closure mismatch")
            exact_hash(stage/name,row["sha256"])
        expect(old_seals(a.target,a.copy_sha)==(rec,prior),"Original owner receipts changed")
        record={"status":"ADDITIVE_GROUND_ART_TRANSFER_VERIFIED_PENDING_RENDER","native_result_sha256":a.result_sha,"author_receipt_sha256":actual["author_receipt_sha256"],"fresh_receipt_sha256":actual["fresh_receipt_sha256"],"review_sha256":a.review_sha,"manifest_sha256":MANIFEST,"target":str(a.target),"old_copy_sha256":a.copy_sha,"old_owner_seals":prior,"old_content_hashes":old,"files":list(rows.values()),"runtime_registration":False,"release_eligible":False,"publication_authority":False}
        with receipt.open("x",encoding="utf8") as out:json.dump(record,out,indent=2);out.flush();os.fsync(out.fileno())
        print(f"{receipt} {sha(receipt)}")
if __name__=="__main__":main()

"""Explicit D-only source staging and read-only validation.

Run only when the owner-coordinated Studio private copy has been created.
Never edit the reference study or previous Lantern build. Existing differing
files are rejected, never overwritten; private packages are not Git files.
"""
import argparse
import hashlib
import json
import shutil
from pathlib import Path

ROOT=Path(r"D:\UnwrittenLands")
SOURCE=ROOT/"LanternLivingGroundStudy"
ORGANIC=ROOT/"ForestOrganicScanStudy"
PLAN=Path(__file__).with_name("StudioGroundSources.json")
def read(p):return json.loads(p.read_text(encoding="utf-8-sig"))
def sha(p):
    with p.open("rb") as stream:return hashlib.file_digest(stream,"sha256").hexdigest()
def stage_ok(stage):
    # The runtime copy is nested and has a separately reviewed owner receipt.
    # Never accept arbitrary siblings, source worktrees, or the reference.
    absolute=stage.absolute()
    stage=stage.resolve(strict=True)
    scope=ROOT.resolve()/"WildwoodStudioRuntime"
    if (stage!=absolute or stage.name!="Project" or stage.parent.parent!=scope or
        len(stage.parent.name)!=12 or any(c not in "0123456789abcdef" for c in stage.parent.name) or
        not (stage/"UnwrittenLands.uproject").is_file() or not (stage/"Content").is_dir()):
        raise ValueError("Studio author requires exact nested D private runtime project")
    copy=stage.parent/"studio-copy.json"
    ticket=stage.parent/"studio-ground-owner-release.json"
    if not copy.is_file() or not ticket.is_file():raise ValueError("Studio owner release absent")
    c,t=read(copy),read(ticket)
    if (t.get("status")!="EXACT_NATIVE_OWNER_RELEASE" or t.get("copy_receipt_sha256")!=sha(copy) or
        t.get("source")!=c.get("source") or Path(c.get("project",""))!=stage or
        c.get("package_built") is not False or c.get("saved_journey_authority") is not False):
        raise ValueError("Studio owner release does not prove this copy")
    prior=Path(t.get("prior_receipt",""))
    if (prior.parent!=ROOT/"Evidence" or prior.resolve()!=prior or not prior.is_file() or
        sha(prior)!=t.get("prior_receipt_sha256")):
        raise ValueError("Studio exact prior native evidence changed")
    return stage
def path_for(base,row):
    p=base/row["package"]
    if not p.resolve().is_relative_to((base/"Content").resolve()):
        raise ValueError("redirected content path")
    return p
def exact(p,row):
    if not p.is_file() or p.stat().st_size!=row["bytes"] or sha(p)!=row["sha256"]:
        raise ValueError(f"source package identity mismatch: {row['package']}")
def source_proofs(folder,plan):
    files={"receipt.json":plan["source_receipt_sha256"],"organic-manifest.json":plan["organic_manifest_sha256"],
           "organic-orh-proof.json":plan["organic_orh_proof_sha256"]}
    for name,digest in files.items():
        p=folder/name
        if not p.is_file() or sha(p)!=digest:raise ValueError("missing exact source proof "+name)
    receipt=read(folder/"receipt.json")
    indexed={x["package"]:x for x in receipt["files"]}
    for row in plan["files"]:
        assert all(indexed[row["package"]][k]==row[k] for k in ("bytes","sha256"))
    derived={x["name"]:x for x in receipt["derived_textures"]}
    for name in ("T_WildwoodLantern_ORH","T_WildwoodLantern_CliffORH"):
        assert len(derived[name]["source_height"])==64 and len(derived[name]["source_orm"])==64
    upland=receipt["runtime_ground_derivation"]["organic_upland"]
    assert upland["fresh_verified"] and not upland["native_compile_errors"]
    org=read(folder/"organic-manifest.json");height=read(folder/"organic-orh-proof.json")
    for asset in ("forest_leaves_02","leaves_forest_ground","forrest_ground_03"):
        raw={x["map"]:x for x in org if x["asset"]==asset}
        packed=next(x for x in height if x["asset"]==asset)
        assert raw["Displacement"]["sha256"]==packed["source_sha256"]["Displacement"]
        assert raw["arm"]["sha256"]==packed["source_sha256"]["arm"] and "B " in packed["channels"]
    return files

def verify_stage(stage):
    stage=stage_ok(stage);plan=read(PLAN)
    proofdir=stage/"Saved/StudioGroundSource"
    proof_hashes=source_proofs(proofdir,plan)
    receipt=read(proofdir/"admitted.json")
    assert receipt["plan_sha256"]==sha(PLAN) and receipt["source_proofs"]==proof_hashes and receipt["files"]==len(plan["files"])
    for row in plan["files"]:exact(path_for(stage,row),row)
    return {"plan_sha256":sha(PLAN),"source_proofs":proof_hashes,"files":plan["files"],
            "texture_bindings":plan["texture_bindings"],"height_provenance":plan["height_provenance"]}

def prepare(stage):
    stage=stage_ok(stage);plan=read(PLAN);proofdir=stage/"Saved/StudioGroundSource"
    if proofdir.exists():raise ValueError("refusing previous Studio input receipt overwrite")
    # Validate ALL exact source and existing destination files before copying.
    for row in plan["files"]:
        exact(path_for(SOURCE,row),row)
        target=path_for(stage,row)
        if target.exists():exact(target,row)
    proven={"receipt.json":SOURCE/"Saved/LanternPrivate/receipt.json",
            "organic-manifest.json":ORGANIC/"manifest.json","organic-orh-proof.json":ORGANIC/"orh-proof.json"}
    expected={"receipt.json":plan["source_receipt_sha256"],"organic-manifest.json":plan["organic_manifest_sha256"],
              "organic-orh-proof.json":plan["organic_orh_proof_sha256"]}
    assert all(sha(path)==expected[name] for name,path in proven.items())
    proofdir.mkdir(parents=True)
    for name,path in proven.items():shutil.copy2(path,proofdir/name)
    source_proofs(proofdir,plan)
    for row in plan["files"]:
        src=path_for(SOURCE,row);dst=path_for(stage,row)
        if not dst.exists():dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(src,dst)
        exact(dst,row)
        exact(src,row)
    with (proofdir/"admitted.json").open("x",encoding="utf8") as stream:
        json.dump({"purpose":"Studio ground inputs only","plan_sha256":sha(PLAN),"source_proofs":expected,
                   "files":len(plan["files"]),"publication_authority":False},stream,indent=2)
    return verify_stage(stage)

if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("--stage",type=Path,required=True)
    args=p.parse_args();r=prepare(args.stage)
    print("STUDIO_GROUND_INPUTS",r["plan_sha256"],len(r["files"]))

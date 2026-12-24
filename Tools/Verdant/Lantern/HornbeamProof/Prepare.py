"""Stage only the 372 audited native Hornbeam closure for isolated rendered proof.
Explicit invocation required; this module never launches Unreal or publishes.
"""
from pathlib import Path
import argparse, hashlib, json, shutil
AUDIT_SHA="8dd7829f3ae107591e9aab99a82315184ed8bcd745d69ec04336dfcfc5963377"
INPUT_SHA="d8dfde5e76f75182887534f0582ddcbba15c0ecf597caeaafd139dc247234fcb"
BASE=Path(r"D:\UnwrittenLands")
AUDIT=BASE/"HornbeamOwnedAudit"
STAGE=BASE/"HornbeamRenderedProof"
VARIANTS=("Forest_01","Forest_03","Forest_05","Forest_08","Forest_09","Forest_10","Field_01","Field_04")
MPC="Content/MSPresets/MS_Foliage_Material/MaterialParameterCollection/MPC_GlobalFoliageActor.uasset"
def digest(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def require(condition,reason):
    if not condition:raise ValueError(reason)
def plan(audit,manifest):
    require(audit["native_read_only"] and audit["source_unchanged"] and audit["motion_status"]=="RENDER_REQUIRED","not the unqualified audited source")
    rows=manifest["files"]
    entries={r["package"]:r for r in rows}
    require(len(rows)==len(entries)==audit["verified_files"],"duplicate/missing input files")
    require(all(not r["eligible_29m"] and not r["eligible_33m"] for r in audit["results"]),"unexpected giant eligibility; reassess")
    selection=[r for r in audit["results"] if any(r["asset"].endswith("_"+v+"_PP") for v in VARIANTS)]
    require(len(selection)==len(VARIANTS),"expected exact original native mesh roster")
    needed=set()
    for row in selection:
        require(4.5<=row["height_m"]<=17 and row["nanite"] and len(row["pp_textures"])==2,"unsupported/missing native mesh or textures")
        require(all(t in row["closure"] for t in row["pp_textures"]) and MPC in row["closure"],"missing original wind dependency")
        needed.update(row["closure"])
    for name in needed:
        p=Path(name)
        require(p.parts[0]=="Content" and p.parts[1] in ("EuropeanHornbeam","MSPresets") and ".." not in p.parts and not p.is_absolute() and p.suffix==".uasset","unapproved file")
        r=entries[name];require(r["bytes"]>0 and len(r["sha256"])==64,"bad file pin")
    return selection,[entries[n] for n in sorted(needed)]
def verified_audit():
    a=AUDIT/"Saved"/"HornbeamNativeAudit.json";m=AUDIT/"Saved"/"HornbeamInput.json"
    require(digest(a)==AUDIT_SHA and digest(m)==INPUT_SHA,"372 evidence changed; stop")
    return plan(json.loads(a.read_bytes()),json.loads(m.read_bytes()))
def run(execute=False):
    chosen,files=verified_audit()
    summary={"assets":[{"asset":r["asset"],"height_m":r["height_m"],"root_min_cm":r["root_min_cm"],"giant_eligible":False} for r in chosen],
             "verified_packages":len(files),"bytes":sum(r["bytes"] for r in files),"status":"PLAN_ONLY"}
    if not execute:return summary
    require(not STAGE.exists(),"fresh isolated stage required; never overwrite")
    require(shutil.disk_usage(BASE).free>summary["bytes"]+35*1024**3,"insufficient space; preserve 30 GiB + 5 GiB render headroom")
    for r in files:
        require(not (BASE/"gaming-mode.gate").exists(),"Player priority; no staging")
        src=(AUDIT/r["package"]).resolve()
        require(src.is_relative_to(AUDIT/"Content") and src.stat().st_size==r["bytes"] and digest(src)==r["sha256"],"audit file mismatch: "+r["package"])
    STAGE.mkdir()
    for r in files:
        require(not (BASE/"gaming-mode.gate").exists(),"Player priority; preserve partial stage, no launch")
        src=AUDIT/r["package"];dst=STAGE/r["package"]
        dst.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(src,dst)
        require(dst.stat().st_size==r["bytes"] and digest(dst)==r["sha256"],"stage file mismatch: "+r["package"])
    project=STAGE/"HornbeamRenderedProof.uproject"
    project.write_bytes((AUDIT/"HornbeamOwnedAudit.uproject").read_bytes())
    saved=STAGE/"Saved";saved.mkdir()
    script=Path(__file__).with_name("Capture.py")
    receipt={"capture_script_sha256":digest(script),"audit_sha256":AUDIT_SHA,"input_sha256":INPUT_SHA,"source":"372 audited private stage",
             "specimens":chosen,"files":files,"project_sha256":digest(project),"publication_authority":False}
    (saved/"ProofInput.json").write_text(json.dumps(receipt,indent=2),encoding="utf8")
    # Native script and its handoff receipt are private; caller supplies exact pinned git source.
    shutil.copyfile(script,saved/script.name)
    summary["stage"]=str(STAGE);summary["capture_script_sha256"]=digest(saved/script.name);summary["status"]="STAGED_NOT_RENDERED"
    return summary
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("--stage",action="store_true",help="Only under reviewed serial native admission")
    print(json.dumps(run(p.parse_args().stage),indent=2))

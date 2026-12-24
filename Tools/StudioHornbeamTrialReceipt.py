"""Read-only audit for a future explicitly reviewed private Hornbeam trial.

Never copies assets, starts Unreal, or writes a receipt unless the root
explicitly invokes --write-reviewed-private-receipt after real motion review.
The checked-in native gate remains empty (fail closed) until the exact emitted
receipt is pinned in source and the private stage is independently admitted.
"""
import argparse
import hashlib
import json
from pathlib import Path

AUDIT_SHA="8dd7829f3ae107591e9aab99a82315184ed8bcd745d69ec04336dfcfc5963377"
MANIFEST_SHA="d8dfde5e76f75182887534f0582ddcbba15c0ecf597caeaafd139dc247234fcb"
PACKAGES=tuple("/Game/EuropeanHornbeam/Geometry/PivotPainter/SM_EuropeanHornbeam_"+x for x in ("Forest_02_PP","Field_02_PP","Field_01_PP"))

def sha(path,algo="sha256"):
    with path.open("rb") as f:return hashlib.file_digest(f,algo).hexdigest()

def checked(path,digest):
    assert path.resolve()==path and path.is_file() and sha(path)==digest,path

def load(path):
    return json.loads(path.read_text(encoding="utf8"))

def qualified_motion(result):
    assert result["status"]=="MEASURED_MOTION_PENDING_VISUAL_REVIEW" and result["source_assets_unchanged"] is True
    assert result["assets_before"]==result["assets_after"]==232 and result["release_eligible"] is False and result["publication_authority"] is False
    witness=result["witness"]
    assert witness["visual_review_required"] is True and witness["release_eligible"] is False
    assert len(witness["rows"])==3
    return witness["rows"]

def exact_stage(stage,files,required):
    assert stage.resolve()==stage and stage.is_dir()
    for rel in required:
        info=files[rel];p=stage/rel
        assert p.resolve()==p and p.is_relative_to(stage/"Content") and p.stat().st_size==info["bytes"]
        checked(p,info["sha256"])

def review(args):
    result=load(args.motion)
    rows=qualified_motion(result)
    checked(args.audit,AUDIT_SHA);checked(args.manifest,MANIFEST_SHA)
    checked(args.native_log,result["native_log_sha256"])
    log=args.native_log.read_text(errors="replace")
    assert "Using Highest Feature Level of D3D12: SM6" in log and 'shaderplatform="PCD3D_SM6"' in log
    assert "HORNBEAM_NATIVE_CAPTURE COMPLETE specimens=3 frames=48" in log
    audit=load(args.audit);manifest=load(args.manifest)
    assert audit["native_read_only"] is True and audit["source_unchanged"] is True and audit["verified_files"]==232
    files={x["package"]:x for x in manifest["files"]}
    assert len(files)==len(manifest["files"])==232
    exact_stage(args.asset_owner,files,files)
    root_review=load(args.review)
    assert root_review["approved_for_private_native_trial"] is True and root_review["reviewed_actual_shadow_and_normal_frames"] is True and root_review["reviewed_actual_root_and_branch_motion"] is True
    assert root_review["motion_result_sha256"]==sha(args.motion) and root_review["native_log_sha256"]==sha(args.native_log)
    selected=tuple(root_review["approved_packages"]);assert selected and len(set(selected))==len(selected) and set(selected)<=set(PACKAGES)
    reviewed_frames=root_review["reviewed_frame_sha256"]
    assert isinstance(reviewed_frames,dict)
    chosen=[];closure=set();seen_frames=set();mask=0
    for v,row in enumerate(rows):
        pkg=PACKAGES[v];g=row["geometry"];proxy=row["proxy"]
        assert g["path"] in (pkg,pkg+"."+pkg.rsplit("/",1)[1])
        assert len(row["frames"])==16
        expected={f"tree{v}-state{s}-frame{f}-shadow{h}.png" for s in (0,1) for f in range(4) for h in (0,1)}
        assert {q["file"] for q in row["frames"]}==expected
        for q in row["frames"]:
            p=args.frames/q["file"];assert p.is_relative_to(args.frames)
            checked(p,q["sha256"]);seen_frames.add(q["file"])
        if pkg not in selected:continue
        assert row["candidate_motion_observed"] is True
        assert set(row["motion"])=={"0","1"} and all(s["status"]=="DIFFERENTIAL_CROWN_MOTION_OBSERVED" for s in row["motion"].values())
        assert proxy["nanite"]==proxy["active_wpo"]=="1" and g["wpo"]=="1" and abs(float(g["seated_bounds_cm"]))<=1
        assert row["textures"] and all(t["fully"]=="1" for t in row["textures"])
        assert any("PosParent" in t["path"] for t in row["textures"]) and any("DirLen" in t["path"] for t in row["textures"])
        assert all(reviewed_frames[q["file"]]==q["sha256"] for q in row["frames"])
        source=next(a for a in audit["results"] if a["asset"]==pkg)
        assert source["nanite"] and len(source["pp_textures"])==2 and len(source["closure"])>=68
        closure.update(source["closure"]);mask|=1<<v
        chosen.append({"variant":v,"package":pkg,"bounds_cm":source["bounds_cm"],"root_min_cm":source["root_min_cm"],
                       "original_materials":[q["source"] for q in source["slots"]],"pivot_textures":source["pp_textures"],
                       "actual_motion":True,"frames":row["frames"]})
    assert len(seen_frames)==48 and len(chosen)==len(selected) and mask
    # This check intentionally refuses mismatching shared MSPresets assets.
    # No overwrite/copy is performed here. Root's dedicated transfer driver
    # must independently protect and seal the target before/after launch.
    if args.stage:exact_stage(args.stage,files,closure)
    receipt={"schema":1,"scope":"private editor trial only; no production authorization","publication_authority":False,
             "release_eligible":False,"approved_mask":mask,"motion_result_sha256":sha(args.motion),
             "native_log_sha256":sha(args.native_log),"manual_review_sha256":sha(args.review),"source_audit_sha256":AUDIT_SHA,
             "input_manifest_sha256":MANIFEST_SHA,"assets":[files[q] for q in sorted(closure)],"variants":chosen}
    return (json.dumps(receipt,sort_keys=True,indent=2)+"\n").encode()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    for arg in ("motion","native-log","frames","audit","manifest","asset-owner","review"):p.add_argument("--"+arg,type=Path,required=True)
    p.add_argument("--stage",type=Path)
    p.add_argument("--write-reviewed-private-receipt",type=Path)
    args=p.parse_args();blob=review(args)
    if args.write_reviewed_private_receipt:
        out=args.write_reviewed_private_receipt;root=Path(r"D:\UnwrittenLands\Tests")
        assert args.stage is not None,"exact already-admitted private stage is required before receipt write"
        assert out.resolve()==out and out.name=="StudioHornbeamTrialReceipt.json" and out.parent.parent==root and out.parent.name.startswith("WayfinderTest-Studio-")
        assert out.parent.is_dir() and not out.exists()
        with out.open("xb") as f:f.write(blob)
    print(json.dumps({"status":"REVIEWED_PRIVATE_RECEIPT_VERIFIED","sha1":hashlib.sha1(blob).hexdigest(),
                      "sha256":hashlib.sha256(blob).hexdigest(),"bytes":len(blob),"receipt_written":bool(args.write_reviewed_private_receipt)}))

if __name__=="__main__":main()

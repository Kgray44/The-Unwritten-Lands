"""Offline paired audit for the exact native one-branch opacity witness.

Do not alter the original native bake or its result. No licensed mask data,
UVs or positions enter the aggregate evidence JSON produced here.
"""
import argparse
import base64
import hashlib
import json
import math
from pathlib import Path

from OpacityGeometry import Mask, area

# Exact original and one-line UE JSON serializer compile repair only.
# This is not a general trust of future source revisions.
NATIVE_SOURCES=("f3d9e36445397fceb9db8eb790eebb25bbe20d6d","fe14475174bed4497431f02ed5f57a2b75ac4745")
NATIVE_ASSET="/Game/Foundry/LanternRTProxy/SM_RT_SKM_Branch_Norway_Spruce_04"
NATIVE_MATERIAL="/Game/Megaplant_Library/Tree_Norway_Spruce/Materials/MI_Norway_Spruce_Foliage_01"
THRESHOLD=.02
FRAGMENT_BUDGET=1_500_000


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream,"sha256").hexdigest()


def ratio(n,d):
    return n/d if d>0 else None


def source_triangles(raws):
    if not isinstance(raws,list) or not raws:
        raise ValueError("empty or malformed native source samples")
    result=[]
    for i,raw in enumerate(raws):
        if not isinstance(raw,list) or len(raw)!=15 or not all(type(x) in (int,float) for x in raw):
            raise ValueError(f"invalid source triangle {i}")
        values=tuple(float(x) for x in raw)
        if not all(math.isfinite(x) for x in values):
            raise ValueError(f"nonfinite source triangle {i}")
        tri=tuple(values[j:j+5] for j in range(0,15,5))
        a=area(tri)
        if not math.isfinite(a) or a<0:
            raise ValueError(f"invalid source physical area {i}")
        result.append((tri,a))
    return result


def mask_from(row):
    n=row["resolution"]
    if type(n) is not int:
        raise ValueError("invalid mask resolution")
    pixels=base64.b64decode(row["mask_u8_base64"],validate=True)
    mask=Mask(pixels,n,row["clip"])
    if mask.count(0,0,n)!=row["opaque_pixels"]:
        raise ValueError("native bake opacity count mismatch")
    return mask


def per_resolution(row,source,budget):
    mask=mask_from(row)
    cells=[]
    for i,(tri,source_area) in enumerate(source):
        try:
            fragments=mask.pieces(tri,budget=budget)
        except ValueError as error:
            # These are geometry refusals from the pinned original algorithm,
            # not a zero-opacity outcome. Unknown implementation errors fail
            # closed instead of entering a convenient denominator.
            reason=str(error)
            if reason not in ("invalid source triangle","degenerate UV triangle","bounded fragmentation work exceeded"):
                raise
            cells.append({"index":i,"source_area_cm2":source_area,"accepted":False,"reason":reason,
                          "retained_area_cm2":None,"fragment_count":None})
            continue
        kept=math.fsum(area(t) for t in fragments)
        if not math.isfinite(kept) or kept>source_area*(1+1e-8)+1e-8:
            raise ValueError(f"clipping increases physical area at sample {i}")
        cells.append({"index":i,"source_area_cm2":source_area,"accepted":True,"reason":None,
                      "retained_area_cm2":kept,"fragment_count":len(fragments)})
    accepted=[x for x in cells if x["accepted"]]
    refused=[x for x in cells if not x["accepted"]]
    full_area=math.fsum(x["source_area_cm2"] for x in cells)
    accepted_area=math.fsum(x["source_area_cm2"] for x in accepted)
    refused_area=math.fsum(x["source_area_cm2"] for x in refused)
    kept=math.fsum(x["retained_area_cm2"] for x in accepted)
    if not math.isclose(accepted_area+refused_area,full_area,rel_tol=1e-12,abs_tol=1e-9):
        raise ValueError("source denominator reconciliation failed")
    reasons={}
    for x in refused:
        reason=x["reason"]
        if reason not in reasons:
            reasons[reason]={"count":0,"source_area_cm2":0.,"sample_indices":[]}
        reasons[reason]["count"]+=1
        reasons[reason]["sample_indices"].append(x["index"])
    for reason,entry in reasons.items():
        entry["source_area_cm2"]=math.fsum(x["source_area_cm2"] for x in refused if x["reason"]==reason)
    report={
        "resolution":row["resolution"],"opaque_pixels":row["opaque_pixels"],"samples":len(cells),
        "accepted_samples":len(accepted),"refused_samples":len(refused),
        "source_area_cm2":full_area,"accepted_source_area_cm2":accepted_area,"refused_source_area_cm2":refused_area,
        "retained_area_on_accepted_cm2":kept,"fragments_on_accepted":sum(x["fragment_count"] for x in accepted),
        "retained_fraction_on_accepted":ratio(kept,accepted_area),
        "full_source_retained_fraction_lower_bound":ratio(kept,full_area),
        "full_source_retained_fraction_upper_bound":ratio(kept+refused_area,full_area),
        "zero_source_area_samples":sum(x["source_area_cm2"]==0 for x in cells),
        "accepted_zero_retained_area_samples":sum(x["retained_area_cm2"]==0 for x in accepted),
        "accepted_zero_fragment_samples":sum(x["fragment_count"]==0 for x in accepted),
        "refusals_by_reason":reasons,
    }
    return cells,report


def audit_pair(a,b,*,budget=20_000,native=False):
    keys=("asset","material","clip","foliage_triangles","exact_bark_triangles","triangles_uv0_xyz")
    if any(a[k]!=b[k] for k in keys):
        raise ValueError("native rows are not identical ordered source triangles/material/clip/roster")
    if a["resolution"]>=b["resolution"]:
        raise ValueError("resolutions must be increasing")
    if native:
        if (a["resolution"],b["resolution"])!=(512,1024):
            raise ValueError("unexpected actual bake resolutions")
        if a["asset"]!=NATIVE_ASSET+"."+NATIVE_ASSET.rsplit("/",1)[-1] or a["material"]!=NATIVE_MATERIAL+"."+NATIVE_MATERIAL.rsplit("/",1)[-1]:
            raise ValueError("unexpected native branch or material")
        if (a["foliage_triangles"],a["exact_bark_triangles"])!=(113911,130071) or len(a["triangles_uv0_xyz"])!=511:
            raise ValueError("unexpected actual source counts")
        if any(not 0<x["opaque_pixels"]<x["resolution"]**2 for x in (a,b)):
            raise ValueError("uniform native bake")
    src=source_triangles(a["triangles_uv0_xyz"])
    # Canonical ordered numeric source fingerprint, not raw geometry output.
    fingerprint=hashlib.sha256(json.dumps(a["triangles_uv0_xyz"],separators=(",",":"),allow_nan=False).encode()).hexdigest()
    ac,ar=per_resolution(a,src,budget)
    bc,br=per_resolution(b,src,budget)
    if ar["source_area_cm2"]!=br["source_area_cm2"]:
        raise ValueError("full source denominators differ")
    pair=[i for i,(x,y) in enumerate(zip(ac,bc)) if x["accepted"] and y["accepted"]]
    same_area=math.fsum(src[i][1] for i in pair)
    unpaired_area=math.fsum(src[i][1] for i in range(len(src)) if i not in pair)
    ak=math.fsum(ac[i]["retained_area_cm2"] for i in pair)
    bk=math.fsum(bc[i]["retained_area_cm2"] for i in pair)
    af=sum(ac[i]["fragment_count"] for i in pair);bf=sum(bc[i]["fragment_count"] for i in pair)
    a_fraction=ratio(ak,same_area);b_fraction=ratio(bk,same_area)
    delta=abs(a_fraction-b_fraction) if a_fraction is not None and b_fraction is not None else None
    if not math.isclose(same_area+unpaired_area,ar["source_area_cm2"],rel_tol=1e-12,abs_tol=1e-9):
        raise ValueError("paired denominator reconciliation failed")
    # Projection is only allowed from the whole accepted ordered sample set.
    # Never extrapolate from a selected, easier subset after refusals.
    no_refusals=not ar["refused_samples"] and not br["refused_samples"]
    projection=math.ceil(bf/len(src)*a["foliage_triangles"]) if no_refusals else None
    feasible=(no_refusals and same_area>0 and delta is not None and delta<=THRESHOLD and
              b_fraction is not None and 0<b_fraction<1 and projection is not None and projection<=FRAGMENT_BUDGET)
    return {
        "scope":"SAMPLED_MASK_GEOMETRY_ONLY_NOT_RENDERED_OR_RELEASE","source_ordered_triangles_sha256":fingerprint,
        "source_sample_count":len(src),"source_area_cm2":ar["source_area_cm2"],
        "resolutions":[ar,br],"paired":{
            "accepted_samples_both":len(pair),"accepted_source_area_both_cm2":same_area,
            "unpaired_samples":len(src)-len(pair),"unpaired_source_area_cm2":unpaired_area,
            "only_low_accepted_indices":[i for i,(x,y) in enumerate(zip(ac,bc)) if x["accepted"] and not y["accepted"]],
            "only_high_accepted_indices":[i for i,(x,y) in enumerate(zip(ac,bc)) if not x["accepted"] and y["accepted"]],
            "both_refused_indices":[i for i,(x,y) in enumerate(zip(ac,bc)) if not x["accepted"] and not y["accepted"]],
            "low_retained_area_cm2":ak,"high_retained_area_cm2":bk,
            "low_fragments":af,"high_fragments":bf,
            "low_retained_fraction":a_fraction,"high_retained_fraction":b_fraction,"absolute_delta":delta,
        },
        "zero_refusals_both":no_refusals,"projected_foliage_fragments":projection,
        "convergence_threshold":THRESHOLD,"fragment_projection_budget":FRAGMENT_BUDGET,
        "status":"PAIRED_FEASIBLE_FOR_SINGLE_BRANCH_AUTHOR" if feasible else "PAIRED_NOT_FEASIBLE",
        "release_eligible":False,
    }


def reconcile_original_metrics(metrics,result):
    """The legacy denominator used accepted source area only. Confirm its
    reported values before interpreting the independently paired metrics."""
    for old,new in zip(metrics,result["resolutions"]):
        if (old["resolution"]!=new["resolution"] or old["sampled"]!=new["samples"] or
            old["refused"]!=new["refused_samples"] or old["fragment_count"]!=new["fragments_on_accepted"]):
            raise ValueError("original native sample/count replay mismatch")
        for x,y in ((old["source_area_cm2"],new["accepted_source_area_cm2"]),
                    (old["retained_area_cm2"],new["retained_area_on_accepted_cm2"])):
            if not math.isclose(x,y,rel_tol=1e-9,abs_tol=1e-7):
                raise ValueError("original native area replay mismatch")
        x=old["retained_fraction"];y=new["retained_fraction_on_accepted"]
        if (x is None)!=(y is None) or (x is not None and not math.isclose(x,y,rel_tol=1e-9,abs_tol=1e-9)):
            raise ValueError("original native fraction replay mismatch")


def audit_native(receipt,stage,log):
    """Bind the actual completed driver, its private sample file hashes and
    the aggregate metrics; never silently rescue a failed author admission."""
    data=json.loads(receipt.read_text(encoding="utf-8-sig"))
    if data.get("status") not in ("MEASURED_FEASIBLE_FOR_SINGLE_BRANCH_AUTHOR","MEASURED_NOT_FEASIBLE"):
        raise ValueError("native bake did not produce a complete measured result")
    if data["source"] not in NATIVE_SOURCES or data["publication_authority"] is not False or data["release_eligible"] is not False:
        raise ValueError("wrong native scope")
    if (not data.get("asset_manifest_before") or data["asset_manifest_after"]!=data["asset_manifest_before"] or
        data["retention_before"]!=data["retention_after"] or digest(log)!=data["actual_native_log_sha256"]):
        raise ValueError("native private asset/retention/log integrity mismatch")
    if "LANTERN_OPACITY_READONLY COMPLETE samples=2 no_asset_save=1" not in log.read_text(errors="replace"):
        raise ValueError("native bake completion marker absent")
    metrics=data["metrics"]
    if len(metrics)!=2 or [x["resolution"] for x in metrics]!=[512,1024]:
        raise ValueError("wrong native measurements")
    raw=[]
    for n,m in zip((512,1024),metrics):
        p=stage/f"private-mask-{n}.json"
        if digest(p)!=m["private_sample_sha256"]:
            raise ValueError("private sample hash mismatch")
        raw.append(json.loads(p.read_text(encoding="utf-8-sig")))
    result=audit_pair(*raw,native=True)
    reconcile_original_metrics(metrics,result)
    result["original_metrics_replayed"]=True
    old_feasible=data["status"]=="MEASURED_FEASIBLE_FOR_SINGLE_BRANCH_AUTHOR"
    paired_feasible=result["status"]=="PAIRED_FEASIBLE_FOR_SINGLE_BRANCH_AUTHOR"
    if old_feasible!=paired_feasible:
        result["status"]="PAIRED_INCONSISTENT_NATIVE_RESULT"
    result.update(actual_native_source=data["source"],native_driver_receipt_sha256=digest(receipt),native_log_sha256=digest(log),
                  original_native_status=data["status"],private_sample_sha256=[m["private_sample_sha256"] for m in metrics])
    return result


def main():
    p=argparse.ArgumentParser()
    p.add_argument("receipt",type=Path);p.add_argument("private_samples",type=Path)
    p.add_argument("native_log",type=Path);p.add_argument("output",type=Path)
    a=p.parse_args()
    allowed=Path(r"D:\UnwrittenLands").resolve()
    if not all(x.resolve().is_relative_to(allowed) for x in (a.receipt,a.private_samples,a.native_log,a.output)):
        raise ValueError("native audit paths must stay on the private D workspace")
    assert not a.output.exists()
    result=audit_native(a.receipt,a.private_samples,a.native_log)
    with a.output.open("x",encoding="utf8") as stream:
        json.dump(result,stream,indent=2,allow_nan=False)


if __name__=="__main__":
    main()

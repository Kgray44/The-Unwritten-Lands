"""Optional private actual grass-bounds arm readback. No performance or
visual pass from bounds readback; no release eligibility."""
import argparse,json,re
from pathlib import Path

def req(ok,msg):
    if not ok:raise ValueError(msg)
def rows(data,event):
    return [dict(re.findall(r"([A-Za-z_][A-Za-z0-9_]*)=([^\s]+)",body))
            for body in re.findall(r"(?m)(?<![A-Za-z0-9_])"+event+r" ([^\r\n]+)",data)]
def inspect(data,request):
    req(request in (0,1),"Explicit baseline or bounds trial")
    req("STUDIO_TEMPORAL_1600 COMPLETE" in data and "STUDIO_COVERAGE FAIL" not in data,"Full actual temporal route required")
    admissions=rows(data,"STUDIO_GRASS_BOUNDS_ADMISSION")
    req(admissions,"Actual known grass admissions missing")
    eligible=[x for x in admissions if x["eligible"]=="1"]
    req(eligible,"No actual qualified grass material")
    for x in admissions:
        req(int(x["request"])==request,"Wrong native request")
        expected=1. if int(x["eligible"]) and request else 1.55
        req(abs(float(x["scale"])-expected)<.01,"Unexpected native bounds scale")
        if x["eligible"]=="1":
            req(all(x[k]=="1" for k in ("exact_grass","exact_mat","material_wpo","component_wpo","dynamic_shadow","auto_invalidation"))
                and abs(float(x["max_wpo_cm"])-45.)<.01 and x["material"].endswith("/MI_LivingGrass.MI_LivingGrass"),
                "Actual material/shadow eligibility disagrees")
    stage=[r for r in rows(data,"STUDIO_GRASS_BOUNDS_STAGE") if r["stage"]=="CoverageForest"]
    req(len(stage)==1,"Exact settled native forest stage")
    q=stage[0];n=int(q["eligible"]);f=int(q["fallback"])
    req(n>0 and int(q["request"])==request and int(q["batches"])==n+f and int(q["instances"])>=n+f,
        "Native resident grass evidence missing")
    req(int(q["tight"])==n*request and int(q["missing_proxy"])==int(q["invalid"])==0 and
        float(q["min_padding_cm"])>=44.9 and float(q["proxy_volume_cm3"])>0.,
        "Actual registered render proxy eligibility/padding/shadows/culls failed")
    return {"status":"MEASURED_GRASS_BOUNDS_RENDER_PROXY_PENDING_VISUAL_AB","request":request,"admissions":len(admissions),
            "eligible_admissions":len(eligible),"settled":q,"release_eligible":False,
            "limitations":"Native exact proxy/readback only; actual matched moving grass, shadow preservation and GPU VSM counters independent gates."}
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("log",type=Path);p.add_argument("--request",type=int,choices=(0,1),required=True);a=p.parse_args()
    print(json.dumps(inspect(a.log.read_text(errors="replace"),a.request),indent=2))

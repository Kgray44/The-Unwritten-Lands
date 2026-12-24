from pathlib import Path
import argparse,hashlib,json,sys
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parents[4]/"Tests"/"Verdant"/"Lantern"))
import WindRenderedRigid as rigid
from Prepare import VARIANTS
EXPECTED={"calm":(0.,0.),"breeze":(.35,.25),"gust":(.85,.65)}

def evaluate(root,report):
    root=root.resolve()
    if report["status"]!="CAPTURED_REVIEW_REQUIRED" or not report.get("source_unchanged") or report["publication_authority"]:raise ValueError("Unqualified native source receipt")
    results=[]
    expected={v for v in VARIANTS};seen=set();used_frames=set()
    for specimen in report["results"]:
        variant=specimen["asset"].split("SM_EuropeanHornbeam_",1)[-1].removesuffix("_PP")
        if variant not in expected or variant in seen or specimen["scale"]!=[1,1,1]:raise ValueError("Non-native or repeated specimen")
        seen.add(variant);views=[]
        if {v["yaw"] for v in specimen["views"]}!={0,90} or len(specimen["views"])!=2:raise ValueError("Both fixed angles required")
        for view in specimen["views"]:
            crops=rigid.projected_bands(view["projection"])
            metrics={}
            for state in ("calm","breeze","gust"):
                read=view["readback"][state]
                if any(abs(read[k]-v)>.0001 for k,v in zip(("Wind Strength","Wind Noise"),EXPECTED[state])):raise ValueError("Wind coefficients do not match state")
                frames=view["frames"][state]
                if len(frames)!=4 or not all(a["t_s"]<b["t_s"] for a,b in zip(frames,frames[1:])):raise ValueError("Native sequence incomplete")
                paths=[]
                for f in frames:
                    p=(root/f["file"]).resolve()
                    if p in used_frames:raise ValueError("Reused native frame path")
                    used_frames.add(p)
                    if not p.is_relative_to(root) or hashlib.sha256(p.read_bytes()).hexdigest()!=f["sha256"]:raise ValueError("Native frame escaped/changed")
                    with Image.open(p) as image:
                        if image.size!=(1600,900):raise ValueError("Native projection differs from capture")
                    paths.append(p)
                metrics[state]=[rigid.pair(a,b,crops) for a,b in zip(paths,paths[1:])]
            verdict={s:rigid.verdict(metrics["calm"],metrics[s]) for s in ("breeze","gust")}
            views.append({"yaw":view["yaw"],"status":verdict,"metrics":metrics,"regions":crops})
        statuses=[v for x in views for v in x["status"].values()]
        # A texture-insufficient second view is inconclusive, but measured rigid or
        # unrooted motion from any angle must never be screened out.
        qualified=(bool(specimen["actual_advanced_branch_slots"]) and
                   any(all(v=="DIFFERENTIAL_CROWN_MOTION_OBSERVED" for v in x["status"].values()) for x in views) and
                   all(v in ("DIFFERENTIAL_CROWN_MOTION_OBSERVED","INSUFFICIENT_TEXTURE") for v in statuses))
        results.append({"asset":specimen["asset"],"native_height_m":specimen["native_height_m"],"views":views,
                        "status":"MOTION_CANDIDATE_REVIEW_REQUIRED" if qualified else "MOTION_NOT_QUALIFIED",
                        "giant_eligible":False})
    if seen!=expected:raise ValueError("Missing planned specimen")
    return {"status":"REVIEW_REQUIRED","publication_authority":False,"scope":"Native authored-material capture only; human visual review and production instance/collision/world parity required","results":results}
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("receipt",type=Path)
    r=p.parse_args().receipt;print(json.dumps(evaluate(r.parent,json.loads(r.read_bytes())),indent=2,allow_nan=False))

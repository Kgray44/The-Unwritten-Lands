"""Verify actual close native screenshots, optionally measure reviewed wood-only
feature regions with reversible subpixel correlation. No branch proof from leaf
silhouette changes, brightness, proxy flags or unreviewed masks.
"""
import argparse,hashlib,json,math,re,sys
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
from WindRendered import gray
from WindRenderedRigid import transform_fit,residuals
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def fields(line):return dict(re.findall(r"(\w+)=([^\s]+)",line))
def req(ok,msg):
    if not ok:raise ValueError(msg)

def local_match(a,b,x,y,radius=10,half=9):
    if min(x,y,a.shape[1]-1-x,a.shape[0]-1-y)<radius+half:return None
    v=a[y-half:y+half+1,x-half:x+half+1];sd=float(v.std())
    if sd<9:return None
    v=(v-v.mean())/sd;side=2*radius+1
    w=b[y-half-radius:y+half+radius+1,x-half-radius:x+half+radius+1]
    candidates=np.lib.stride_tricks.sliding_window_view(w,v.shape).reshape(-1,v.size)
    mu=candidates.mean(1);sigma=candidates.std(1);ok=sigma>=9
    scores=np.full(len(candidates),-2.,dtype=float)
    scores[ok]=np.mean((candidates[ok]-mu[ok,None])*v.reshape(1,-1),1)/sigma[ok]
    score=scores.reshape(side,side);iy,ix=np.unravel_index(np.argmax(score),score.shape)
    if ix in (0,side-1) or iy in (0,side-1) or score[iy,ix]<.88:return None
    best=score[iy,ix];ys,xs=np.indices(score.shape);other=score[(abs(xs-ix)+abs(ys-iy)>2)]
    if best-max(other,default=-2)<.04:return None
    def vertex(l,c,r):
        d=l-2*c+r
        if d>=-1.e-5:return 0.
        return float(np.clip(.5*(l-r)/d,-.5,.5))
    dx=ix-radius+vertex(score[iy,ix-1],best,score[iy,ix+1])
    dy=iy-radius+vertex(score[iy-1,ix],best,score[iy+1,ix])
    return dx,dy,float(best)

def track(a,b,box,step=16):
    x0,y0,x1,y1=map(int,box);req(20<=x0<x1<=1516 and 20<=y0<y1<=1516 and x1-x0>=38 and y1-y0>=38,"Invalid manually reviewed region")
    kept=[];eligible=0
    for y in range(y0+9,y1-9,step):
        for x in range(x0+9,x1-9,step):
            eligible+=1;q=local_match(a,b,x,y)
            if q is None:continue
            dx,dy,c=q;tx,ty=int(round(x+dx)),int(round(y+dy));rev=local_match(b,a,tx,ty)
            if rev is None:continue
            if math.hypot(tx+rev[0]-x,ty+rev[1]-y)>.75:continue
            kept.append((x,y,dx,dy,c))
    return kept,eligible

def motion_pair(a,b,boxes):
    bands={k:track(a,b,v) for k,v in boxes.items()}
    if any(len(v[0])<8 or len(v[0])<.25*v[1] for v in bands.values()):
        return {"status":"INSUFFICIENT_WOOD_TEXTURE","accepted_and_attempted":{k:[len(v[0]),v[1]] for k,v in bands.items()}}
    accepted={k:np.asarray(v[0],float) for k,v in bands.items()}
    total=np.vstack(list(accepted.values()));model=transform_fit(total)
    anchor=transform_fit(accepted.get("anchor",accepted.get("contact")))
    def stats(k):
        v=accepted[k];mag=np.linalg.norm(v[:,2:4],axis=1)
        return {"matches":len(v),"attempted":bands[k][1],"median_motion":float(np.median(mag)),
                "global_p90":float(np.percentile(residuals(v,model),90)),
                "anchor_p90":float(np.percentile(residuals(v,anchor),90))}
    return {"status":"MEASURED","regions":{k:stats(k) for k in bands},"global_rotation_deg":float(np.degrees(model[2])),"anchor_rotation_deg":float(np.degrees(anchor[2]))}

def check_annotation(annotation,allframes):
    req(annotation["wood_only_manual_review"] is True and annotation["independent_branch_groups_reviewed"] is True,"Wood-only manual ROI review required")
    views=annotation["views"];req(set(views)=={"0","1","2"},"All three same-pose views")
    for k,v in views.items():
        first=allframes[(int(k),0,0,0)]
        req(v["reference_sha256"]==sha(first),"Exact actual reviewed image hash")
        boxes=v["boxes"];req(set(boxes)==({"contact","lower_trunk"} if k=="0" else {"anchor","tip_a","tip_b"}),"Actual wood-only distinct groups")
        vals=list(boxes.values())
        for i,a in enumerate(vals):
            for b in vals[:i]:req(a[2]<=b[0] or b[2]<=a[0] or a[3]<=b[1] or b[3]<=a[1],"Wood ROI groups overlap")
    return views

def inspect(folder,log,annotation=None):
    folder=Path(folder);lines=Path(log).read_text(errors="replace").splitlines()
    req(any("HORNBEAM_CLOSE_END code=0 reason=close capture complete, woody feature annotation required" in x for x in lines),"Actual terminal absent")
    def records(kind):return [fields(x) for x in lines if kind+" " in x]
    proxy,=records("HORNBEAM_CLOSE_PROXY");specimen=int(proxy["specimen"])
    req(proxy["nanite"]==proxy["active_wpo"]=="1" and abs(float(proxy["seat_cm"]))<1 and proxy["wpo_disable_cm"]==proxy["cull_end"]=="0","Actual source root/WPO")
    req(proxy["asset"].endswith(("_Field_02_PP","_Forest_02_PP")),"Actual selected source specimen")
    decl=records("HORNBEAM_CLOSE_DECL");wind=records("HORNBEAM_CLOSE_WIND");views=records("HORNBEAM_CLOSE_VIEW");frames=records("HORNBEAM_CLOSE_FRAME");images=records("HORNBEAM_CLOSE_IMAGE");tex=records("HORNBEAM_CLOSE_TEXTURE")
    req(len(decl)==4 and len(views)==3 and len(wind)==48 and len(frames)==len(images)==36 and all(x["fully"]=="1" for x in tex),"Exact native actual receipt count")
    req(any("PosParent" in x["path"] for x in tex) and any("DirLen" in x["path"] for x in tex),"Actual hierarchy textures")
    for x in decl:req(x["found"]=="1","Actual source scalar")
    captured={};proof=[]
    for view in range(3):
        viewrows=[x for x in frames if int(x["view"])==view]
        first=viewrows[0];req(all(all(x[k]==first[k] for k in ("eye","aim","fov","center","size","ui")) for x in viewrows),"Actual fixed close camera")
        req(first["size"]=="1536,1536" and first["fov"]=="16" and first["ui"]=="0","Real close viewport state")
        for state in (0,1):
            for shadow in (0,1):
                parameters=[x for x in wind if (int(x["view"]),int(x["state"]),int(x["shadow"]))==(view,state,shadow)]
                req(sorted(int(x["key"]) for x in parameters)==[0,1,2,3],"Actual scalar arm count")
                for x in parameters:
                    k=int(x["key"]);expected=.35 if k==3 else (float(decl[k]["value"]) if state else 0.)
                    req(x["set"]==x["read"]=="1" and abs(float(x["requested"])-expected)<1e-6 and abs(float(x["observed"])-expected)<1e-6,"Actual scalar arm state")
                for sample in range(3):
                    k=(view,state,shadow,sample)
                    f,=[x for x in frames if (int(x["view"]),int(x["state"]),int(x["shadow"]),int(x["sample"]))==k]
                    im,=[x for x in images if (int(x["view"]),int(x["state"]),int(x["shadow"]),int(x["sample"]))==k]
                    req(f["shadows"]==str(int(shadow==0)) and int(im["completion_frame"])>int(f["actual_frame"]) and int(im["max"])-int(im["min"])>20,"Actual completed shadow arm")
                    p=folder/f"tree{specimen}-view{view}-state{state}-frame{sample}-shadow{shadow}.png"
                    with Image.open(p) as z:req(z.size==(1536,1536) and max(q[1] for q in z.convert("RGB").getextrema())>20,"Actual nonblank close frame")
                    captured[k]=p;proof.append({"file":p.name,"sha256":sha(p),"frame":f,"completion":im})
    out={"status":"MEASURED_CLOSE_NATIVE_PENDING_WOOD_ANNOTATION","specimen":proxy,"views":views,"frames":proof,"release_eligible":False,"candidate_motion_observed":False}
    if annotation is None:return out
    boxes=check_annotation(annotation,captured);results={};passes=[]
    for view in range(3):
        for shadow in (0,1):
            pairs={}
            for state in (0,1):
                images=[gray(captured[(view,state,shadow,k)]) for k in range(3)]
                pairs[str(state)]=[motion_pair(a,b,boxes[str(view)]["boxes"]) for a,b in zip(images,images[1:])]
            measured=all(q["status"]=="MEASURED" for group in pairs.values() for q in group)
            passed=False
            if measured:
                calm,breeze=pairs["0"],pairs["1"]
                if view==0:passed=all(max(q["regions"][k]["median_motion"] for q in breeze)<=max(1.,max(q["regions"][k]["median_motion"] for q in calm)+.5) for k in ("contact","lower_trunk"))
                else:
                    passed=all(max(q["regions"][k][metric] for q in breeze)>max(1.25,max(q["regions"][k][metric] for q in calm)+.5) for k in ("tip_a","tip_b") for metric in ("global_p90","anchor_p90"))
                    passed=passed and max(q["regions"]["anchor"]["anchor_p90"] for q in breeze)<=1.
            results[f"{view}/{shadow}"]={"pairs":pairs,"passed":passed};passes.append(passed)
    out.update(status="MEASURED_CLOSE_WOOD_ONLY_PENDING_VISUAL_REVIEW",candidate_motion_observed=all(passes),wood_motion=results)
    return out
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("folder");p.add_argument("log");p.add_argument("--annotation",type=Path);a=p.parse_args()
    print(json.dumps(inspect(a.folder,a.log,json.loads(a.annotation.read_text()) if a.annotation else None),indent=2))

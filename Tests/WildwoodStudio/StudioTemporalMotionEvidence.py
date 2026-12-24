"""Native 2560x1600 evidence. No inference from preset or SDR PNG to HDR.
Pixel differences are qualitative motion evidence, not branch deformation proof.
"""
import hashlib,math,re,struct
from pathlib import Path
from PIL import Image,ImageChops
def req(ok,msg):
    if not ok:raise ValueError(msg)
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def fields(s):return dict(re.findall(r"([a-zA-Z_][a-zA-Z0-9_]*)=([^ ]+)",s.strip()))
def rows(data,key):return [fields(x) for x in re.findall(r"(?m)"+key+r" ([^\r\n]+)",data)]
def single(data,key):
    r=rows(data,key);req(len(r)==1,"Unique "+key);return r[0]
def finite(x):
    v=float(x);req(math.isfinite(v),"Nonfinite timing");return v
def screenshot(p):
    with p.open("rb") as f:head=f.read(24)
    req(head[:8]==b"\x89PNG\r\n\x1a\n" and struct.unpack(">II",head[16:24])==(2560,1600),"Not actual 2560x1600 PNG")
    with Image.open(p) as im:
        extrema=im.convert("RGB").getextrema()
        req(any(hi>lo for lo,hi in extrema),"Blank native capture")
    return {"path":str(p),"sha256":sha(p),"bytes":p.stat().st_size}
def motion_delta(a,b):
    with Image.open(a) as x,Image.open(b) as y:
        # Ignore HUD/edge; no registration or synthetic sharpen.
        d=ImageChops.difference(x.convert("RGB").crop((128,128,2432,1472)),y.convert("RGB").crop((128,128,2432,1472)))
        hist=d.histogram();n=d.width*d.height*3
        return sum(hist[i] for i in range(768) if i%256>8)/n
def inspect(data,profile,ev,read_images=True):
    req("STUDIO_TEMPORAL_1600 COMPLETE" in data and "STUDIO_COVERAGE FAIL" not in data and "Fatal error" not in data,"Actual native route incomplete")
    begins=rows(data,"STUDIO_TEMPORAL_WINDOW_BEGIN");ends=rows(data,"STUDIO_TEMPORAL_WINDOW_END")
    req([x["phase"] for x in begins]==["Pan","Walk"] and [x["phase"] for x in ends]==["Pan","Walk"],"Exactly independent pan/walk")
    render=rows(data,"STUDIO_TEMPORAL_RENDER");out={}
    caches=rows(data,"STUDIO_TEMPORAL_CAMERA_CACHE")
    req(len(caches)==7 and [x["phase"] for x in caches]==["Pan"]+["Temporal"+r+c for r in ("Canopy","Ground") for c in "ABC"],"Actual game camera cache and capture settings absent")
    for row in caches:
        finite(row["blur"]);finite(row["max"]);req(row["override"] in ("0","1"),"Actual blur override state")
    for a,b in zip(begins,ends):
        phase=a["phase"];start=int(a["frame"]);end=int(b["end_frame"]);minimum=90 if phase=="Pan" else 20
        req(int(b["start_frame"])==start and end>start and a["screenshot"]==b["screenshot"]=="0","Timing frame interval")
        count=int(b["frames"]);req(count>=minimum and int(b["gpu_samples"])>=count*.8 and int(b["raster_samples"])>=count*.8 and int(b["skipped"])<=max(2,count//10),"Actual timing availability")
        req(finite(b["seconds"])>=(6 if phase=="Pan" else 1.6),"Real interval duration")
        req((finite(b["yaw_abs_max"])>=20 and finite(b["distance_cm"])<=20) if phase=="Pan" else finite(b["distance_cm"])>=100,"Actual player pan/walk authority")
        for name in ("wall","engine","gpu_latest"):req(0<finite(b[name+"_p95_ms"])<=finite(b[name+"_p99_ms"]),"Actual timing percentiles")
        observed=[x for x in render if start<=int(x["frame"])<=end]
        req(len(observed)>=(5 if phase=="Pan" else 1),"Actual submitted render family absent")
        for x in observed:
            req(x["output"]==x["target"]=="2560,1600" and min(map(int,x["primary"].split(",")))>0,"Actual output/internal resolution")
            req(x["fixed"]=="1" and abs(finite(x["ev"])-ev)<=.0001 and all(x[k]=="1" for k in ("gi","diffuse","direct","sky","fog")),"Actual locked family settings")
            req(x["hdr"]==x["hdr_target"]=="0","This route is SDR only")
            for k in ("blur","blur_max","blur_quality","dof_quality","history_pct"):finite(x[k])
        out[phase]={"timing":b,"render_readbacks":observed}
    captures=rows(data,"STUDIO_TEMPORAL_CAPTURE");shots=rows(data,"STUDIO_MATERIAL_SHOT");readiness=rows(data,"STUDIO_CAPTURE_READY")
    req([(x["role"],x["sample"]) for x in captures]==[(k,str(i)) for k in ("Canopy","Ground") for i in range(3)],"Six separate actual pose samples")
    req(all(int(x["frame"])>int(ends[-1]["end_frame"]) for x in captures),"Screenshot contaminated performance interval")
    req(len(shots)==6,"Six actual native screenshots, no others")
    seq={}
    for role in ("Canopy","Ground"):
        selected=[x for x in captures if x["role"]==role];images=[];views=[]
        req(all(finite(x["camera_drift_cm"])<=2 and finite(x["angle_deg"])<=.1 and x["screenshot"]=="1" for x in selected),"Fixed camera drift")
        req(all(finite(a["time"])<finite(b["time"]) for a,b in zip(selected,selected[1:])),"Ordered actual wind frames")
        for i,row in enumerate(selected):
            name="Temporal"+role+"ABC"[i];frame=int(row["frame"])
            corresponding=[q for q in shots if q["shot"]==name and int(q["frame"])==frame and q["visual"]=="0" and q["buffer"]=="Lit"]
            req(len(corresponding)==1,"Actual screenshot frame mismatch")
            req(any(x["stage"]=="Forest"+name and 0<=frame-int(x["frame"])<=2 and x["shaders"]==x["assets"]==x["compiling"]=="0" and x["editor_manager"]=="1" and int(x["streak"])>=8 for x in readiness),"Actual final capture shader/asset readiness absent")
            related=[x for x in render if abs(int(x["frame"])-frame)<=12]
            req(related and all(x["output"]==x["target"]=="2560,1600" and x["fixed"]=="1" and abs(finite(x["ev"])-ev)<=.0001 and x["hdr"]==x["hdr_target"]=="0" for x in related),"Capture resolved view identity")
            views.append({"capture":row,"shot":corresponding[0],"render":related})
            if read_images:images.append(screenshot(profile/"Saved/Screenshots"/("StudioCoverageForest"+name+".png")))
        deltas=[motion_delta(Path(a["path"]),Path(b["path"])) for a,b in zip(images,images[1:])] if read_images else []
        seq[role]={"native_frames":views,"images":images,"encoded_changed_channel_fraction_gt8":deltas,"visual_deformation_qualified":False}
    gust=[finite(x["gust"]) for x in captures]+[finite(x[k]) for x in ends for k in ("gust_min","gust_max")]
    return {"status":"MEASURED_TEMPORAL_1600_PENDING_VISUAL_REVIEW","windows":out,"camera_cache_blur":caches,"temporal_frames":seq,"actual_gust_span":max(gust)-min(gust),"gust_change_observed":max(gust)-min(gust)>.01,"hdr_qualified":False,"release_eligible":False,"gpu_latency_note":"Latest completed RHI timing samples; not exact per-frame GPU timestamp pairing.","pixel_motion_note":"Encoded frame differences do not establish differential branch or grass deformation."}

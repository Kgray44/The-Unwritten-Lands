"""Analyze exact actual native velocity/depth/color crops, not a fabricated optical-flow render.
SM5+ UE5.9 Common.ush gamma encoding. Clear pixels are explicitly missing stored
motion; adjacent observed camera reprojection is distinct from engine private
previous view state. No automatic foliage label, temporal stability or release.
"""
from pathlib import Path
import argparse, hashlib, json, re
import numpy as np

def req(ok,msg):
    if not ok: raise ValueError(msg)

def sha(path):
    with path.open("rb") as f: return hashlib.file_digest(f,"sha256").hexdigest()

def decode(raw):
    q=raw[...,:2].astype(np.float64)
    stored=np.any(q!=0.,axis=-1)
    v=(q/65535.-32767./65535.)/(.499*.5)
    v=.5*v*np.abs(v);v[~stored]=np.nan
    return stored,v

def pixels(ndc,w,h):
    return ndc*np.asarray([w*.5,-h*.5])

def read_meta(p):
    m=dict(x.split("=",1) for x in p.read_text(encoding="utf8").splitlines())
    req(m["engine_previous_camera_claim"]=="0" and m["zero_clear_not_zero_motion"]=="1" and
        m["raw_velocity_contains_camera_and_object"]=="1" and m["prepost_scene_color_not_final_output"]=="1","Exact raw diagnostic semantics")
    req(int(m["frame"])==int(m["previous_observed_frame"])+1 and int(m["channels"]) in (2,4),"Actual adjacent renderer observation, supported raw velocity format")
    if "owner_tick_frame" in m:
        req(m["owner_tick_lag"]=="1" and m["owner_tick_same_as_gpu_constant"]=="0" and int(m["owner_tick_frame"])+1==int(m["submitted_frame"])==int(m["frame"]),"Actual late owner ticker to exact next submitted view")
    if "collection_current_valid" in m:
        req(m["collection_gpu_constant_claim"]=="0" and m["collection_current_valid"] in ("0","1") and m["collection_previous_valid"] in ("0","1"),"CPU collection readback only")
        if m["collection_current_valid"]=="1":req(int(m["collection_current_frame"])==int(m["frame"]),"Exact actual submitted collection frame")
        if m["collection_previous_valid"]=="1":req(m["collection_current_valid"]=="1" and int(m["collection_previous_frame"])==int(m["previous_observed_frame"]),"Exact adjacent collection history")
        for role in ("current","previous"):vector(m,"collection_"+role,2)
    return m

def vector(m,k,n):
    a=np.asarray([float(x)for x in m[k].split(",")]);req(len(a)==n and np.isfinite(a).all(),"finite "+k);return a

def camera_only(m,depth):
    x0,y0,x1,y1=vector(m,"rect",4);cx,cy,cw,ch=vector(m,"crop",4);w=x1-x0;h=y1-y0
    req((cw,ch)==(128,128) and w>0 and h>0 and x0<=cx and y0<=cy and cx+cw<=x1 and cy+ch<=y1,"Raw actual rect/crop alignment")
    xx,yy=np.meshgrid(np.arange(128)+cx+.5,np.arange(128)+cy+.5)
    z=depth.astype(np.float64)
    clip=np.stack([2*(xx-x0)/w-1.,1.-2*(yy-y0)/h,z,np.ones_like(z)],axis=-1)
    current=vector(m,"current_noaa",16).reshape(4,4)
    jittered=vector(m,"current_jittered",16).reshape(4,4)
    prior=vector(m,"previous_observed_noaa",16).reshape(4,4)
    world=clip@np.linalg.inv(jittered)
    n=world@current;old=world@prior
    valid=(z>0)&(z<=1)&np.isfinite(world).all(axis=-1)&(np.abs(world[...,3])>1e-14)&(n[...,3]*world[...,3]>0)&(old[...,3]*world[...,3]>0)
    with np.errstate(divide="ignore",invalid="ignore"):
        motion=pixels(n[...,:2]/n[...,3,None]-old[...,:2]/old[...,3,None],w,h)
    valid&=np.isfinite(motion).all(axis=-1)
    return valid,motion,(w,h)

def summarize(meta,logrows):
    m=read_meta(meta);base=meta.with_name(meta.name.removesuffix(".meta.txt"))
    v=Path(str(base)+".velocity.u16");z=Path(str(base)+".device.f32");c=Path(str(base)+".scene.rgba16f")
    ch=int(m["channels"]);req(v.stat().st_size==128*128*ch*2 and z.stat().st_size==128*128*4 and c.stat().st_size==128*128*8,"Exact committed raw payload bytes")
    match=(int(m["serial"]),int(m["frame"]))
    req(match in logrows,"Actual native commit marker")
    rr=logrows[match]
    req(rr["phase"]==m["phase"] and int(rr["previous_observed"])==int(m["previous_observed_frame"]) and int(rr["channels"])==ch and tuple(map(int,m["crop"].split(",")[:2]))==(int(rr["x"]),int(rr["y"])),"Actual native crop marker identity")
    if "owner_tick_frame" in m:
        req(rr["owner_tick_frame"]==m["owner_tick_frame"] and rr["submitted_frame"]==m["submitted_frame"] and rr["owner_tick_lag"]=="1","Actual independent native owner tick association")
    raw=np.fromfile(v,dtype="<u2").reshape(128,128,ch);depth=np.fromfile(z,dtype="<f4").reshape(128,128)
    color=np.fromfile(c,dtype="<f2").reshape(128,128,4)
    stored,ndc=decode(raw);valid,cam,shape=camera_only(m,depth)
    observed=pixels(ndc,*shape);valid&=stored
    err=np.linalg.norm(observed-cam,axis=-1)
    uq=np.linalg.norm(observed,axis=-1);cq=np.linalg.norm(cam,axis=-1)
    def stat(values,mask):
        a=values[mask];return dict(count=int(len(a)),median=float(np.median(a)),p95=float(np.percentile(a,95)))if len(a)else dict(count=0,median=None,p95=None)
    return dict(serial=match[0],frame=match[1],phase=m["phase"],crop=int(rr["crop"]),native_owner_wind=vector(m,"owner_wind",2).tolist(),native_gust=float(m["owner_gust"]),owner_tick_frame=int(m["owner_tick_frame"]) if "owner_tick_frame" in m else None,owner_tick_same_as_gpu_constant=False,
        actual_collection_readback={k:(vector(m,"collection_"+k,2).tolist() if m.get("collection_"+k+"_valid")=="1" else None) for k in ("current","previous")},collection_gpu_constant_claim=False,
        actual_payloads={p.name:sha(p)for p in (meta,v,z,c)},clear_missing_pixels=int((~stored).sum()),stored_pixels=int(stored.sum()),
        finite_prepost_scene_color_pixels=int(np.isfinite(color).all(axis=-1).sum()),valid_depth_stored_pixels=int(valid.sum()),
        actual_stored_motion_px=stat(uq,valid),observed_adjacent_camera_reprojection_px=stat(cq,valid),
        residual_not_yet_object_identity_px=stat(err,valid))

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--profile",type=Path,required=True);p.add_argument("--log",type=Path,required=True);p.add_argument("--output",type=Path,required=True);a=p.parse_args()
    root=Path(r"D:\UnwrittenLands");req(a.profile.resolve()==a.profile and a.profile.parent==root/"Tests" and a.profile.name.startswith("WayfinderTest-Studio-Coverage-") and a.log.resolve()==a.log and a.log.is_relative_to(root/"Evidence") and a.output.resolve()==a.output and a.output.is_relative_to(root/"Evidence") and not a.output.exists(),"Exact private D-only evidence scope")
    text=a.log.read_text(encoding="utf8",errors="replace");rows={}
    for item in re.findall(r"STUDIO_TEMPORAL_VELOCITY_COMMIT ([^\r\n]+)",text):
        v=dict(re.findall(r"(\w+)=([^\s]+)",item));k=(int(v["serial"]),int(v["frame"]));req(k not in rows and v["raw"]=="1" and v["diagnostic_only"]=="1","Unique real commit marker");rows[k]=v
    req(rows,"Actual raw texture commits, no mock")
    metas=sorted((a.profile/"Saved/TemporalVelocity").glob("*.meta.txt"))
    req(len(metas)==len(rows),"All committed metadata/raw files")
    captures=[summarize(m,rows)for m in metas]
    # Independent CPU readback before each main-view family submission.
    # Absence remains missing. GPU constant content is not established.
    submits={}
    for item in re.findall(r"STUDIO_TEMPORAL_MPC_SUBMIT ([^\r\n]+)",text):
        v=dict(re.findall(r"(\w+)=([^\s]+)",item));key=(int(v["serial"]),int(v["frame"]))
        req(key not in submits and v["gpu_constant_claim"]=="0","Unique actual submitted CPU MPC")
        submits[key]=v
    for row in captures:
        collection=row["actual_collection_readback"];key=(row["serial"],row["frame"])
        if collection["current"] is None:
            req(collection["previous"] is None and key not in submits,"Missing collection raw metadata must not contradict observed submission")
            continue
        req(key in submits and np.allclose(vector(submits[key],"current",2),collection["current"],rtol=0,atol=1e-8),"Actual current collection log/metadata match")
        if collection["previous"] is not None:
            prior=(key[0],key[1]-1)
            req(submits[key]["previous_valid"]=="1" and int(submits[key]["previous_frame"])==prior[1] and prior in submits and np.allclose(vector(submits[key],"previous",2),collection["previous"],rtol=0,atol=1e-8) and np.allclose(vector(submits[prior],"current",2),collection["previous"],rtol=0,atol=1e-8),"Actual adjacent previous submission log/metadata match")
        else:req(submits[key]["previous_valid"]=="0","Previous collection availability exact")

    # Require both actual moved camera windows and multiple samples before
    # even calling the diagnostic complete; no invented image/ROI acceptance.
    actual_phases={x["phase"]for x in captures};req(actual_phases=={"Pan","Walk"},"Both actual gameplay temporal phases")
    out=dict(status="ACTUAL_NATIVE_RAW_PRIMARY_VELOCITY_DEPTH_PENDING_MASKED_TEMPORAL_REVIEW",actual_game_log_sha256=sha(a.log),actual_captures=captures,
             native_motion_vector_texture=True,engine_previous_camera_claim=False,object_identity_mask_qualified=False,final_output_temporal_qualified=False,
             motion_blur_reintroduced=False,release=False)
    with a.output.open("x",encoding="utf8")as f:json.dump(out,f,indent=2)
    print(a.output,sha(a.output))
if __name__=="__main__":main()

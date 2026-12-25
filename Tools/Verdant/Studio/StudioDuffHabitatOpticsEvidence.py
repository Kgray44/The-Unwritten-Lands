"""Strict terrain material comparison: actual owner, camera, completed files.
CPU collision candidate points are NOT a proof of raster occupancy.
"""
from pathlib import Path
import hashlib,re,math
from PIL import Image
import StudioSurfaceReadbackEvidence as B
SCENES=("Forest","Bank","Raised");SHOTS=("Wide","Ground")
BUFFERS=("Lit","BaseColor","Roughness","WorldNormal")
def req(v,why):
    if not v:raise ValueError(why)
def inspect(raw,profile,buffer,trial,stamp,wet=False):
    req(buffer in BUFFERS and stamp in raw and "STUDIO_COVERAGE FAIL" not in raw and not re.search(r"Fatal error|DXGI_ERROR_DEVICE_(?:HUNG|REMOVED)|GPU Crashed",raw,re.I),"Actual native failure/stamp")
    req("RADIANCE_DEVICE allowed=1 requested=1 enabled=1 sun=0 lumen=1 lighting=0 fog=0 safe=0" in raw,"Actual HWGI/VSM")
    end=B.one(B.rows(raw,"STUDIO_DUFF_HABITAT_COMPLETE"),"Actual complete route")
    req(end["scenes"]=="3" and end["frames"]=="6" and end["dry_crouch"]=="1" and end["raster_occupancy_verified"]=="0","Actual six native captures")
    result={}
    for scene in SCENES:
        rr=B.one((x for x in B.rows(raw,"STUDIO_COVERAGE_LIGHT") if x["scene"]==scene),"Actual renderer scene")
        req(all(rr[k]=="1" for k in ("rt","rt_enable","lumen_hw","gi_method","vsm","volumetric")),"Actual renderer stage")
        for shot in SHOTS:
            label=scene+shot;frame=B.one((x for x in B.rows(raw,"STUDIO_MATERIAL_SHOT") if x["scene"]==scene and x["shot"]==shot),"Actual shot")
            # Existing Wide uses exact native readiness name. Do not alter source logs.
            stage=scene+("WidePostDiagnostic" if shot=="Wide" else shot)
            ready=[x for x in B.rows(raw,"STUDIO_CAPTURE_READY") if x["stage"]==stage and 0<=int(frame["frame"])-int(x["frame"])<=2 and x["editor_manager"]=="1" and all(x[k]=="0" for k in ("shaders","assets","compiling")) and int(x["streak"])>=8]
            req(ready,"Actual capture readiness")
            patched=raw if shot!="Wide" else re.sub(r"(STUDIO_CAPTURE_READY stage=)"+stage+r"( frame=\d+ )",r"\g<1>"+scene+"Wide"+r"\g<2>",raw)
            q=B.shot_proof(patched,scene,shot,buffer,-4.614979)
            texsum=B.one((x for x in B.rows(raw,"STUDIO_GROUND_TEXTURES") if x["scene"]=="Habitat"+label),"Actual shot terrain texture residency")
            textures=[x for x in B.rows(raw,"STUDIO_GROUND_TEXTURE") if x["scene"]=="Habitat"+label]
            req(texsum["ready"]=="1" and int(texsum["bindings"])==int(texsum["source_exact"])==int(texsum["non_default"])==int(texsum["resident"])==len(textures)==15 and texsum["unexpected_virtual"]=="0","Actual selected all 15 terrain textures")
            req(len({x["parameter"] for x in textures})==15 and all(x["bound"]==x["source_exact"]==x["resource"]=="1" and x["default"]=="0" and x["virtual"]=="0" for x in textures),"Actual genuine resident terrain texture bindings")
            owner=B.one((x for x in B.rows(raw,"STUDIO_DUFF_HABITAT_OWNER") if x["stage"]=="Habitat"+label),"Actual live film")
            req(owner["trial"]==str(int(trial)) and owner["ready"]=="1" and owner["has_scalar"]==str(int(trial)) and owner["has_mid_scalar"]=="1","Actual authored master declaration and inert/live MID film")
            master="M_WildwoodStudioDuffHabitatOptics" if trial else "M_WildwoodStudioGroundDuffTileableRock"
            folder="DuffHabitatOptics" if trial else "DuffTileableRock"
            req(owner["base"]==f"/Game/Foundry/StudioTerrain/{folder}/{master}.{master}","Actual exact master")
            o,w,r=(float(owner[k]) for k in ("owner","written","rain"))
            req(all(math.isfinite(x) and 0<=x<=1 for x in (o,w,r)) and abs(o-w)<=.002 and abs(float(owner["scalar"])-w)<=.0001,"Actual weather owner and MID")
            if not wet:req(max(o,w,r)<=.002,"Actual dry-only trial")
            else:req(o>.002 and w>.002,"Actual positive surface film")
            summary=B.one((x for x in B.rows(raw,"STUDIO_DUFF_HABITAT_TERRAIN_CANDIDATES") if x["scene"]==scene and x["shot"]==shot),"Actual terrain candidate grid")
            samples=[x for x in B.rows(raw,"STUDIO_DUFF_HABITAT_TERRAIN_CANDIDATE") if x["scene"]==scene and x["shot"]==shot]
            req(summary["viewport"]=="1280,720" and len(samples)==int(summary["count"]) and len({x["grid"] for x in samples})==len(samples) and summary["frame"]==frame["frame"],"Actual terrain candidate grid count")
            for x in samples:req(x["frame"]==frame["frame"] and x["raster_occupancy_verified"]=="0" and len(B.vector(x["local_cm"]))==3 and len(B.vector(x["collision_normal"]))==3,"Actual CPU-only physical terrain point")
            done=B.one((x for x in B.rows(raw,"STUDIO_DUFF_HABITAT_FRAME_COMPLETE") if x["label"]==label),"Actual completed frame")
            req(done["request_frame"]==frame["frame"] and int(done["complete_frame"])>int(done["request_frame"]),"Actual frame chronology")
            p=Path(profile)/"Saved/Screenshots"/f"StudioCoverage{label}-Readback-{buffer}.png"
            req(p.is_file() and p.stat().st_size==int(done["bytes"]),"Actual completed file bytes")
            with Image.open(p) as f:
                req(f.format=="PNG" and f.size==(1280,720),"Actual screenshot PNG");f.load();req(any(hi>lo for lo,hi in f.convert("RGB").getextrema()),"Actual image not blank")
            q.update(owner=owner,renderer=rr,terrain_textures=textures,terrain_candidates=samples,image=str(p),image_sha256=hashlib.sha256(p.read_bytes()).hexdigest())
            result[label]=q
    return {"shots":result,"buffer":buffer,"trial":trial,"wet":wet,"release_eligible":False,"raster_occupancy_verified":False}
def compare(control,trial):
    req(control["buffer"]==trial["buffer"] and not control["trial"] and trial["trial"] and control["wet"]==trial["wet"],"Opposed exact material arms")
    out={}
    for label,a in control["shots"].items():
        b=trial["shots"][label]
        req(B.close(a["eye"],b["eye"],2.) and B.close(a["rotation"],b["rotation"],.05) and B.close(a["pawn"],b["pawn"],2.) and abs(a["fov"]-b["fov"])<=.01,"Actual same pose")
        req(a["actual_megaplant_season"]==b["actual_megaplant_season"],"Actual foliage season unchanged")
        req(all(a["renderer"][k]==b["renderer"][k] for k in ("rt","rt_enable","lumen_hw","gi_method","vsm","volumetric","adaptation")),"Actual renderer identical")
        req(all(abs(float(a["owner"][k])-float(b["owner"][k]))<=.002 for k in ("owner","written","rain")),"Actual physical owner matched")
        req({x["parameter"]:x["asset"] for x in a["terrain_textures"]}=={x["parameter"]:x["asset"] for x in b["terrain_textures"]},"Actual all terrain source textures unchanged")
        aa={x["grid"]:x for x in a["terrain_candidates"]};bb={x["grid"]:x for x in b["terrain_candidates"]}
        matches=[k for k in aa.keys()&bb.keys() if B.close(B.vector(aa[k]["local_cm"]),B.vector(bb[k]["local_cm"]),3.) and B.close(B.vector(aa[k]["collision_normal"]),B.vector(bb[k]["collision_normal"]),.05)]
        req(len(matches)>=3,"Insufficient actual common physical terrain candidate points "+label)
        out[label]={"common_physical_candidates":matches,"raster_occupancy_verified":False}
    return {"status":"MATCHED_ACTUAL_HABITAT_OPTICS_PENDING_PIXEL_ROI_REVIEW","shots":out,"release_eligible":False}

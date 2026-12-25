"""Offline actual matched close specimen evidence. Does not claim pixel material identity."""
import hashlib,math,re
from pathlib import Path
from PIL import Image
TARGETS={"BankCelandine":("eb21d94886ba946f","/StudioGroundArtCC0/celandine_01/"),"BankTuft":("665a67b552c794ad","/StudioGroundArtCC0/grass_medium_02/"),"ForestFern":("3a15379f686eec2d","/Scans/Fern/fern_02_2k/")}
BUFFERS=("Lit","BaseColor","ShadingModel","SubsurfaceColor")
PHYSICS_BUFFERS=BUFFERS+("Roughness","WorldNormal")
def rows(raw,marker):
    return [dict(re.findall(r"([a-z_0-9]+)=([^ ]+)",line.strip())) for line in raw.splitlines() if marker+" " in line]
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def verify(log,folder,physics=False):
    raw=Path(log).read_text(errors="replace")
    channels=PHYSICS_BUFFERS if physics else BUFFERS
    targets=dict(TARGETS)
    if physics:
        selected=rows(raw,"STUDIO_GROUND_PHYSICS_GRASS_TARGET")
        assert len(selected)==1 and selected[0]["target"]=="ForestGrass" and selected[0]["role"]=="5" and selected[0]["actual_seated"]=="1"
        assert re.fullmatch("[0-9a-f]{16}",selected[0]["id"]) and re.search(r"/Scans/Grass/grass_medium_01_2k/StaticMeshes/grass_medium_01_large_[abc]_LOD0",selected[0]["source"])
        targets["ForestGrass"]=(selected[0]["id"],"/Scans/Grass/grass_medium_01_2k/")
    assert raw.count(f"STUDIO_GROUND_TRANSMISSION_MACRO PASS targets={len(targets)} channels={len(channels)} matched_camera=1 matched_owner_light=1 optical_material_identity=0 release=0")==1
    views=rows(raw,"STUDIO_GROUND_TRANSMISSION_VIEW"); pixels=rows(raw,"STUDIO_GROUND_TRANSMISSION_PIXELS"); slots=rows(raw,"STUDIO_GROUND_TRANSMISSION_SLOT")
    assert len(views)==len(pixels)==len(targets)*len(channels) and len(slots)==len(targets)*(len(channels)+1)
    out={}
    for target,(sid,fragment) in targets.items():
        s=[v for v in slots if v["scene"]==target];assert len(s)==len(channels)+1
        binding={tuple(v[k] for k in ("id","source","slot","source_material","effective","master","same_source","blend","two_sided","foliage","rooted","wpo","actual_index")) for v in s}
        assert len(binding)==1
        b=next(iter(binding));assert b[0]==sid and fragment in b[1] and b[2]=="0" and b[8:12]==("1","1","1","1")
        if target=="ForestFern":assert "/MI_LivingFern.MI_LivingFern" in b[4]
        elif target=="ForestGrass":assert "/MI_LivingGrass.MI_LivingGrass" in b[4] and b[1]==selected[0]["source"]
        else:assert b[3]==b[4] and fragment in b[4]
        items={};first=None;camera_ref=None
        shot_rows=rows(raw,"STUDIO_GROUND_MACRO_SHOT")
        render_rows=rows(raw,"STUDIO_MATERIAL_RENDER_FAMILY")
        def vec(value):return tuple(map(float,value.split(",")))
        def near(a,b,tol):return len(a)==len(b) and max(abs(x-y) for x,y in zip(a,b))<=tol
        for buffer in channels:
            v=[x for x in views if x["target"]==target and x["buffer"]==buffer];q=[x for x in pixels if x["target"]==target and x["buffer"]==buffer]
            assert len(v)==len(q)==1 and v[0]["id"]==q[0]["id"]==sid and v[0]["actual_view"]==v[0]["calm"]=="1" and q[0]["optical_identity"]=="0"
            coords=tuple(float(y) for k in ("projected_box","root","upper") for y in q[0][k].split(","))
            assert len(coords)==8 and all(math.isfinite(x) for x in coords) and 0<=coords[0]<coords[2]<2560 and 0<=coords[1]<coords[3]<1600
            if first is None:first=coords
            else:assert max(abs(x-y) for x,y in zip(first,coords))<=2.5,"actual projected position drift"
            shots=[x for x in shot_rows if x["target"]==target and x["phase"]==buffer and x["seq"]=="0"]
            assert len(shots)==1 and shots[0]["id"]==sid
            native=shots[0];camera=(vec(native["eye_cm"]),vec(native["rotation"]),float(native["fov"]));frame=int(native["frame"])
            if camera_ref is None:camera_ref=camera
            else:assert near(camera[0],camera_ref[0],.25) and near(camera[1],camera_ref[1],.025) and abs(camera[2]-camera_ref[2])<=.01
            pitch,yaw,_=map(math.radians,camera[1]);aim=(math.cos(pitch)*math.cos(yaw),math.cos(pitch)*math.sin(yaw),math.sin(pitch))
            matching=[x for x in render_rows if abs(int(x["frame"])-frame)<=12 and x["fixed"]=="1" and abs(float(x["ev"])+4.614979)<=.0001 and
                      x["visual"]==str(int(buffer!="Lit")) and x["buffer"]==(buffer if buffer!="Lit" else "None") and near(vec(x["eye"]),camera[0],2.) and near(vec(x["aim"]),aim,.01)]
            assert matching,"Actual frame-local render-family buffer/pose/fixed EV missing"
            path=Path(folder)/f"StudioGroundTransmission{target}{buffer}0.png"
            with Image.open(path) as image:
                assert image.size==(2560,1600)
                # Zero subsurface is a valid failure observation, not a missing image.
                if buffer!="SubsurfaceColor":assert any(high>low for low,high in image.convert("RGB").getextrema())
            items[buffer]={"image":str(path),"sha256":sha(path),"projected_geometry":coords,"render_family_frames":[int(x["frame"]) for x in matching],"actual_fixed_ev":-4.614979,"actual_shot_frame":frame,"actual_eye":camera[0],"actual_aim":aim}
        out[target]={"actual_slot":b,"buffers":items}
        if physics:out[target]["scene_linear_grid"]=scene_grid(raw,items)
    return {"status":"ACTUAL_MATCHED_CLOSE_GROUND_BUFFERS_PENDING_PIXEL_REVIEW","log_sha256":sha(Path(log)),"targets":out,"pixel_material_association":False,"fixed_ev_render_family_verified":True,"physical_grid_measured":physics,"incident_irradiance_claim":False,"release_eligible":False}


def scene_grid(raw,items):
    """Use existing actual pre-exposure-normalized radiance samples only.
    A coarse footprint does not prove optical material identity or irradiance.
    """
    import numpy as np
    lit=items["Lit"];goal=lit["actual_shot_frame"];eye=lit["actual_eye"];aim=lit["actual_aim"]
    candidates={}
    for record in rows(raw,"STUDIO_GROUND_SCENE_LINEAR_GRID"):
        frame=int(record["frame"])
        if abs(frame-goal)>12:continue
        if max(abs(a-float(b)) for a,b in zip(eye,record["eye"].split(",")))>2.:continue
        if max(abs(a-float(b)) for a,b in zip(aim,record["aim"].split(",")))>.01:continue
        assert record["grid"]=="64,36" and record["x0"]=="16" and math.isfinite(float(record["pre"])) and float(record["pre"])>0
        y=int(record["row"]);assert 8<=y<28
        row=tuple(tuple(map(float,x.split(","))) for x in record["rgb"].split(";"))
        assert len(row)==32 and all(len(rgb)==3 and all(math.isfinite(x) for x in rgb) for rgb in row)
        d=candidates.setdefault(frame,{"pre":record["pre"],"rows":{}})
        assert d["pre"]==record["pre"] and y not in d["rows"]
        d["rows"][y]=row
    complete=[f for f,v in candidates.items() if set(v["rows"])==set(range(8,28))]
    assert complete,"No actual same-pose Lit scene-linear grid"
    frame=min(complete,key=lambda f:abs(f-goal));g=candidates[frame]
    # Conservative whole sample-neighborhood model class, not a material-ID mask.
    # Coordinates derived from actual 2560x1600 output and 64x36 readback grid.
    brand=np.array(Image.open(items["ShadingModel"]["image"]).convert("RGB"))
    base=np.array(Image.open(items["BaseColor"]["image"]).convert("RGB"))
    rough=np.array(Image.open(items["Roughness"]["image"]).convert("RGB"))
    normal=np.array(Image.open(items["WorldNormal"]["image"]).convert("RGB"))
    sss=np.array(Image.open(items["SubsurfaceColor"]["image"]).convert("RGB"))
    box=lit["projected_geometry"][:4];groups={"TwoSidedFoliage":[],"DefaultLit":[]}
    for y,row in g["rows"].items():
        for i,rgb in enumerate(row):
            x=i+16;px=int((x+.5)*2560/64);py=int((y+.5)*1600/36)
            if not (box[0]+8<=px<=box[2]-8 and box[1]+8<=py<=box[3]-8):continue
            patch=brand[py-8:py+9,px-8:px+9,:]
            for label,color in (("TwoSidedFoliage",(123,123,230)),("DefaultLit",(89,255,89))):
                if np.all(patch==color):
                    groups[label].append({"grid_xy":[x,y],"pixel_xy":[px,py],"scene_linear_rgb":rgb,"BaseColor_encoded":base[py,px].tolist(),"Roughness_encoded":rough[py,px].tolist(),"WorldNormal_encoded":normal[py,px].tolist(),"SubsurfaceColor_encoded":sss[py,px].tolist()})
    return {"actual_scene_frame":frame,"actual_pre_exposure":float(g["pre"]),"actual_lit_shot_frame":goal,"grid_shape":[64,36],"sample_classes":groups,"optical_material_identity":False,
            "foliage_sample_status":"MEASURED_SPATIAL_CLASS" if groups["TwoSidedFoliage"] else "INSUFFICIENT_COARSE_FOOTPRINT",
            "incident_irradiance_claim":False,"interpretation":"Actual scene-linear radiance with sampled frame pre-exposure removed. May include GI, direct, fog and BSDF; no isolated incident irradiance, material identity or ratio to encoded screenshot is asserted."}

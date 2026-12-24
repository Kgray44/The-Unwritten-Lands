"""Exact disposable HW/SW profile and actual seven-mode route evidence."""
import hashlib,re,struct
MODES=(0,6,14,5,12,13,0)
SCENES=("Forest","Raised")
def profile_ini(hardware):
    if hardware not in (True,False):raise ValueError("Explicit hardware bool required")
    h=int(hardware)
    groups=("Resolution","ViewDistance","AntiAliasing","Shadow","GlobalIllumination","Reflection","PostProcess","Texture","Effects","Foliage","Shading","Landscape")
    # Same previous actual qualification profile, 1280x720 only. User
    # settings remain unmodified: these INIs are created under fresh profile.
    return ("[/Script/Engine.GameUserSettings]\nVersion=5\n"
            "ResolutionSizeX=1280\nResolutionSizeY=720\nLastUserConfirmedResolutionSizeX=1280\nLastUserConfirmedResolutionSizeY=720\n"
            "FullscreenMode=1\nLastConfirmedFullscreenMode=1\nbUseVSync=False\nbUseDynamicResolution=False\n"
            f"[Radiance.Graphics]\nHardware={h}\nLumen={h}\nSun=0\nFog=0\nReflections=0\nSamples=1\nShelter=0\nStarting=False\n"+
            "[ScalabilityGroups]\n"+"\n".join(f"sg.{g}Quality={100 if g=='Resolution' else 3}" for g in groups)+"\n")

def actual_profile(data,hardware):
    rows=re.findall(r"STUDIO_COVERAGE_LIGHT scene=(\w+) rt=(-?\d+) rt_enable=(-?\d+) lumen_hw=(-?\d+) gi_method=(-?\d+) vsm=(-?\d+) volumetric=(-?\d+) adaptation=(-?\d+)",data)
    if [r[0] for r in rows]!=["Forest","Bank","Raised","Slope","Offtrail","ForestReturn"]:
        raise ValueError("Actual matched route lighting rows missing")
    if any(int(r[3])!=int(hardware) or int(r[4])!=1 or int(r[5])!=1 or (hardware and int(r[1])!=1) for r in rows):
        raise ValueError("Actual hardware selection differs from generated profile")
    return dict(profile="hardware" if hardware else "software",rows=rows,normal_surface_cache_claim=False)

def inspect(data,profile):
    if "STUDIO_LUMEN_HIT_FAIL" in data:raise ValueError("Native geometry witness failed")
    rows=re.findall(r"STUDIO_LUMEN_HIT scene=(\w+) sequence=(\d+) mode=(\d+) actual_render_mode=(\d+) hardware=1 surface_cache_only=1 frame=(\d+) camera=(.*?) rotation=(.*?) fov=([.\d]+)",data)
    result={}
    if len(rows)!=len(SCENES)*len(MODES):raise ValueError("Actual hardware mode frames incomplete")
    for scene in SCENES:
        group=[r for r in rows if r[0]==scene]
        if tuple(int(r[1]) for r in group)!=tuple(range(len(MODES))) or tuple(int(r[2]) for r in group)!=MODES or any(r[2]!=r[3] for r in group):
            raise ValueError("Actual render mode sequence mismatch")
        frames=[int(r[4]) for r in group]
        if any(b-a<24 for a,b in zip(frames,frames[1:])):raise ValueError("Insufficient actual render settling frames")
        if data.count(f"STUDIO_LUMEN_HIT_COMPLETE scene={scene} frames=7 restored=1 no_hit_lighting=1")!=1:
            raise ValueError("Actual mode restoration missing")
        images=[]
        for i,row in enumerate(group):
            file=profile/"Saved/Screenshots"/f"StudioHit{scene}-{i:02}.png"
            with file.open("rb") as f:header=f.read(24)
            if header[:8]!=b"\x89PNG\r\n\x1a\n" or header[12:16]!=b"IHDR" or struct.unpack(">II",header[16:24])!=(1280,720) or file.stat().st_size<8192:
                raise ValueError("Actual native screenshot invalid")
            with file.open("rb") as f:digest=hashlib.file_digest(f,"sha256").hexdigest()
            images.append(dict(mode=int(row[2]),frame=int(row[4]),camera=row[5],rotation=row[6],fov=float(row[7]),sha256=digest,file=str(file)))
        result[scene]=images
    # Identical dark diagnostic images may be real evidence, not a reason
    # to select different pixels or silently retry. No photometric claim.
    skinned={}
    for scene in SCENES:
        native=re.findall(r"STUDIO_SKELETAL_RT scene="+scene+r" ([^\r\n]+)",data)
        if len(native)!=1:raise ValueError("Actual representative instanced skinned readback missing")
        fields=dict(piece.split("=",1) for piece in native[0].split(" ") if "=" in piece)
        if fields.get("observed")=="1":
            if fields.get("nanite_mesh")!="1" or fields.get("mode")!="0" or fields.get("submission_claim")!="0":
                raise ValueError("Unexpected actual skinned proxy state")
        skinned[scene]=fields
    return dict(status="MEASURED_HARDWARE_GEOMETRY_DIAGNOSTIC_PENDING_VISUAL_REVIEW",scenes=result,actual_instanced_skinned_readback=skinned,
                actual_render_readback=True,hit_lighting_mode1=False,output_restored=True,actual_ray_submission_claim=False,
                exposure_locked_claim=False,physical_illumination_qualified=False)

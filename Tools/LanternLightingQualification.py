"""Matched real editor-game Lantern lighting witness, called under canonical worker lock.
No owner profile, private asset edit, publication authority or native launch on import.
"""
import hashlib
from collections import Counter
import json
import math
import os
from pathlib import Path
import re
import subprocess
import sys
import time

from PIL import Image
import numpy as np
from GroundContactQualification import native_integrity,private_path,require_job,digest
from EditorFlightQualification import editor_identity

ARMS=(("ControlSoftware",False,0,0),("TwinSoftware",True,0,0),
      ("TwinHardware",True,1,0),("TwinHardwareEye4",True,1,23),("ControlHardware",False,1,0))
SITES=("Ground","Dense","Edge","Clearing","Bend","Bank","High")


def native_litter_binding_attested(text,twin,required):
    bound=re.findall(r"LANTERN_LITTER_BOUND native=(\d+) digest=([0-9a-f]+) snapshot=([0-9a-f]+)",text)
    if not twin:return not bound and "LANTERN_LITTER_BOUND" not in text
    if not bound:return not required and "LANTERN_LITTER_BOUND" not in text
    return all(n=="1" and d.lower()=="845b1ddb" and int(a,16)!=0 for n,d,a in bound)


def route(twin):
    commands=["205:Genesis.BookRoute LanternValleys","410:Genesis.BookRoute "+("LanternTwin" if twin else "LanternControl"),
              "528:Genesis.BookRoute LanternResume"]
    for i,name in enumerate(SITES):
        frame=940+330*i
        commands.extend((f"{frame}:Genesis.BookRoute LanternSite{name}",f"{frame+300}:Shot"))
    return ",".join(commands),940+330*(len(SITES)-1)+300


def config(hardware,shade):
    groups=("Resolution","ViewDistance","AntiAliasing","Shadow","GlobalIllumination","Reflection","PostProcess","Texture","Effects","Foliage","Shading","Landscape")
    # UE5.9 ValidateSettings wipes the entire generated user INI if Version
    # is missing/obsolete, including the Radiance section. Pin native v5.
    return ("[/Script/Engine.GameUserSettings]\nVersion=5\n"
            "ResolutionSizeX=1600\nResolutionSizeY=900\nLastUserConfirmedResolutionSizeX=1600\nLastUserConfirmedResolutionSizeY=900\n"
            "FullscreenMode=1\nLastConfirmedFullscreenMode=1\nbUseVSync=False\nbUseDynamicResolution=False\n"
            "[Radiance.Graphics]\n"+f"Hardware={hardware}\nLumen={hardware}\nSun=0\nFog=0\nReflections=0\nSamples=1\nShelter={shade}\nStarting=False\n"+
            "[ScalabilityGroups]\n"+"\n".join(f"sg.{g}Quality={100 if g=='Resolution' else 3}" for g in groups)+"\n")


def image_stats(file,site):
    with Image.open(file) as im:
        if im.size!=(1600,900):raise ValueError("Native screenshot resolution differs")
        # Ground-facing comparison excludes HUD, edges, and sky. Other sites
        # use a central scene crop, not a threshold selecting desired pixels.
        box=(320,465,1280,790) if site=="Ground" else (320,180,1280,770)
        a=np.asarray(im.convert("RGB").crop(box),dtype=np.float32)/255.
    luma=a@np.array((.2126,.7152,.0722),dtype=np.float32)
    chroma=a.max(axis=2)-a.min(axis=2)
    return dict(luma_p05=float(np.percentile(luma,5)),luma_p50=float(np.percentile(luma,50)),luma_p95=float(np.percentile(luma,95)),
        black_fraction=float(np.mean(luma<.025)),white_fraction=float(np.mean(luma>.96)),
        pale_neutral_fraction=float(np.mean((luma>.65)&(chroma<.075))),r_mean=float(a[:,:,0].mean()),
        g_mean=float(a[:,:,1].mean()),b_mean=float(a[:,:,2].mean()))


def read_scene_samples(log):
    """Keep the latest valid scene-linear patches per settled camera site.

    RGB was divided by its own render-frame pre-exposure on GPU readback,
    not sampled from the final screenshot. Missing remains explicit.
    """
    sites={}; current=None
    pattern=r"LANTERN_SCENE_LINEAR frame=(\d+) pre=(\S+) eye=(\S+) aim=(\S+) left=(\S+) right=(\S+)"
    for line in log.splitlines():
        match=re.search(r"LANTERN_SITE name=(\w+) twin=",line)
        if match:
            current=match[1] if match[1] in SITES else None
        sample=re.search(pattern,line)
        if not current or not sample:continue
        try:
            pre=float(sample[2]); parts=[tuple(map(float,sample[i].split(","))) for i in (3,4,5,6)]
            if pre<=0 or not math.isfinite(pre) or any(len(v)!=3 or not all(map(math.isfinite,v)) for v in parts):continue
            sites[current]={"frame":int(sample[1]),"pre_exposure":pre,"eye":parts[0],"aim":parts[1],"left_scene_rgb":parts[2],"right_scene_rgb":parts[3]}
        except ValueError:continue
    return sites


def actual_pixels_supported(rows):
    # Red flag only for severe clipping/material washout; never claim beauty
    # by passing a statistical threshold. Owner visual comparison remains separate.
    ground=rows["Ground"]["stats"]
    if ground["pale_neutral_fraction"]>.40 or ground["white_fraction"]>.40 or ground["black_fraction"]>.75:
        return False
    return True


def severe_shadow_regressions(control,twin):
    """Reject profound *added* clipping at any matched actual camera site.
    A dark but consistent scene is not itself a failure; this test is not an
    aesthetic grade or an instruction to brighten naturally shaded places.
    """
    if set(control)!=set(SITES) or set(twin)!=set(SITES):
        raise ValueError("Exact matched seven-site lighting image set required")
    rows=[]
    for site in SITES:
        a,b=control[site]["stats"],twin[site]["stats"]
        values=[a["black_fraction"],a["luma_p50"],b["black_fraction"],b["luma_p50"]]
        if not all(math.isfinite(v) and 0.<=v<=1. for v in values):
            raise ValueError("Nonphysical matched lighting statistic")
        delta=b["black_fraction"]-a["black_fraction"]
        if b["black_fraction"]>=.50 and delta>=.30 and b["luma_p50"]<.05:
            rows.append({"site":site,"control_black_fraction":a["black_fraction"],
                "twin_black_fraction":b["black_fraction"],"black_fraction_delta":delta,
                "control_median":a["luma_p50"],"twin_median":b["luma_p50"]})
    return rows


def meadow_materials_attested(text):
    # A general source-slot receipt can come from Underwood rather than a
    # live streamed Meadow component. Require every actual tile admission
    # in this arm to have the corresponding registered material witness.
    draws=Counter(re.findall(r"LANTERN_MEADOW tile=(-?\d+,-?\d+) mesh=(\S+) count=[1-9]\d*",text))
    bound=Counter(re.findall(r"LANTERN_MEADOW_MATERIAL tile=(-?\d+,-?\d+) mesh=(\S+) correct=1 material=/Game/Foundry/RuntimeFoliage/MI_LanternGrassOpaque\.MI_LanternGrassOpaque actual_blend=0 two_sided=1",text))
    all_bindings=len(re.findall(r"LANTERN_MEADOW_MATERIAL tile=",text))
    return bool(draws) and draws==bound and all_bindings==sum(bound.values()) and len({mesh for _,mesh in draws})==17 and "LANTERN_GAP meadow" not in text


def regular_skin_args(job,arm,twin,hardware):
    if arm!="TwinRegularSkinHardware":return []
    if not (job.get("ray_roster_matched_diagnostic") and job.get("ray_regular_skin_diagnostic") and twin and hardware==1):
        raise ValueError("Explicit nonpublishing hardware regular skin diagnostic required")
    return ["-LanternRTRegularSkinTrial"]


def regular_skin_attested(text,expected):
    prefix=r"/Game/Megaplant_Library/Tree_(?:Norway_Spruce|European_Aspen)/\S+"
    draws=Counter(re.findall(r"LANTERN_DRAW form=(\d+) mesh=("+prefix+r") count=([1-9]\d*)",text))
    actual=Counter(re.findall(r"LANTERN_RT_REGULAR_SKIN form=(\d+) mesh=("+prefix+r") count=([1-9]\d*) registered=1 force_non_nanite=1 provider=1",text))
    count=text.count("LANTERN_RT_REGULAR_SKIN ")
    young=Counter(re.findall(r"LANTERN_UNDERWOOD role=(?:aspen_sapling|spruce_sapling) mesh=("+prefix+r") count=([1-9]\d*) scale=1",text))
    young_actual=Counter(re.findall(r"LANTERN_RT_REGULAR_YOUNG role=(?:aspen_sapling|spruce_sapling) mesh=("+prefix+r") count=([1-9]\d*) registered=1 force_non_nanite=1 provider=1",text))
    young_count=text.count("LANTERN_RT_REGULAR_YOUNG ")
    if not expected:return count==0 and young_count==0
    return (bool(draws) and actual==draws and count==sum(actual.values()) and sum(int(row[2])*n for row,n in actual.items())==8922
            and bool(young) and young_actual==young and young_count==sum(young_actual.values()) and sum(int(row[1])*n for row,n in young_actual.items())==3929)


def regular_proxy_sites_attested(text,expected):
    rows=re.findall(r"LANTERN_RT_REGULAR_SITE name=(\w+) total=12851 regular=12851 nanite=0 missing=0",text)
    n=text.count("LANTERN_RT_REGULAR_SITE ")
    return (rows==list(SITES) and n==len(SITES)) if expected else n==0


def cohort_args(job,arm,twin,hardware):
    flags={"TwinYoungRayIsolation":"-LanternRTIsolateYoung","TwinMatureRayIsolation":"-LanternRTIsolateMature","TwinStaticAssemblyVisual":"-LanternRTIsolateMature"}
    if arm not in flags:return []
    if not (job.get("ray_roster_matched_diagnostic") and job.get("ray_cohort_diagnostic") and twin and hardware==1):
        raise ValueError("Explicit nonpublishing cohort isolation required")
    return [flags[arm]]


def exact_proxy_args(job,arm,twin,hardware):
    if not job.get("ray_exact_proxy_diagnostic"):return []
    if not (job.get("ray_cohort_diagnostic") and job.get("lantern_private",{}).get("exact_proxy_trial") and arm in ("TwinMatureRayIsolation","TwinStaticAssemblyVisual") and twin and hardware==1):
        raise ValueError("Explicit isolated exact static ray proxy diagnostic required")
    return ["-LanternRTExactStaticProxy"]+(["-LanternRTStaticVisualDiagnostic"] if arm=="TwinStaticAssemblyVisual" else [])

def exact_proxy_attested(text,expected,arm="TwinMatureRayIsolation"):
    prefix="LANTERN_RT_EXACT_PROXY_SITE "
    if not expected:return prefix not in text
    visual=arm=="TwinStaticAssemblyVisual"
    pattern=prefix+rf"name=(\w+) count=8922 ray=8922 no_raster={0 if visual else 8922} indirect=8922 missing=0 lumen_scene=8922 representation=8922 hidden_mature={8922 if visual else 0} card_main=8922 hidden_indirect={0 if visual else 8922}"
    return re.findall(pattern,text)==list(SITES) and text.count(prefix)==len(SITES)

def cohort_attested(text,arm):
    prefix="LANTERN_RT_COHORT_SITE "
    if arm not in ("TwinYoungRayIsolation","TwinMatureRayIsolation","TwinStaticAssemblyVisual"):return prefix not in text
    counts="8922 rt_young=0" if arm=="TwinYoungRayIsolation" else "0 rt_young=3929"
    rows=re.findall(prefix+r"name=(\w+) mature=8922 young=3929 nanite=12851 missing=0 rt_mature="+counts+r" global_rt=1",text)
    return rows==list(SITES) and text.count(prefix)==len(SITES)


SPLIT_MODES={"TwinSplitSWVSM":(1,0,0),"TwinSplitSWSun":(1,0,1),
             "TwinSplitHWVSM":(1,1,0),"TwinSplitHWSun":(1,1,1)}

# No-fog arms are diagnostic only: remove the aerial veil to discriminate
# surface irradiance from illuminated mist. Never ship these overrides.
SURFACE_MODES={"TwinSplitSWVSMNoFog":(1,0,0),"TwinSplitSWSunNoFog":(1,0,1),
               "TwinSplitHWVSMNoFog":(1,1,0),"TwinSplitHWSunNoFog":(1,1,1),
               "TwinSplitHWSunRayFog":(1,1,1), "TwinSplitHWVSMHitNoFog":(1,1,0), "TwinSplitHWVSMHit":(1,1,0)}
SPLIT_MODES.update(SURFACE_MODES)

def fog_state(arm):
    return (int(arm=="TwinSplitHWSunRayFog"),int(not arm.endswith("NoFog")))

def surface_args(arm):
    if arm not in SURFACE_MODES:return []
    return ["-LanternSurfaceDiagnostic"]

def hit_lighting(arm):
    return int(arm in ("TwinSplitHWVSMHitNoFog","TwinSplitHWVSMHit"))

def surface_console(arm):
    commands=""
    if arm in SURFACE_MODES and arm.endswith("NoFog"):
        commands+=",r.Fog 0,r.VolumetricFog 0"
    if hit_lighting(arm):
        commands+=",r.Lumen.HardwareRayTracing.LightingMode 1,r.Lumen.HardwareRayTracing.HitLighting.Allowed 1,r.Lumen.HardwareRayTracing.HitLighting.ForceOpaque 0"
    return commands

def surface_sites_attested(text,arm):
    prefix="LANTERN_RT_SURFACE_SITE "
    if arm not in SURFACE_MODES:return prefix not in text
    injection,fog=fog_state(arm)
    pattern=prefix+rf"name=(\w+) fog={fog} volume={fog} injection={injection} hit={hit_lighting(arm)} allowed=1 force_opaque=0"
    if re.findall(pattern,text)!=list(SITES) or text.count(prefix)!=len(SITES):return False
    # Actual rendered view can override the global CVar; exact site witness
    # from render thread confirms the engine's mode selection conditions.
    if not hit_lighting(arm):return True
    current=None;observations={}
    for line in text.splitlines():
        site=re.search(r"LANTERN_SITE name=(\w+) twin=",line)
        if site:current=site[1] if site[1] in SITES else None
        view=re.search(r"LANTERN_RT_SURFACE_VIEW frame=(\d+) mode=(\d+) override=(\d+) raygen=(\d+) gi=(\d+)",line)
        if current and view:observations[current]=tuple(map(int,view.groups()[1:]))
    return set(observations)==set(SITES) and all(v[0]==1 and v[1] in (0,3) and v[2:]==(1,1) for v in observations.values())

def render_mode(job,arm,hardware,twin):
    if arm not in SPLIT_MODES:return hardware,hardware,0
    if not (job.get("ray_split_diagnostic") and job.get("ray_roster_matched_diagnostic") and twin and hardware==1):
        raise ValueError("Explicit split sun/indirect hardware diagnostic required")
    return SPLIT_MODES[arm]

def mode_sites_attested(text,arm,mode):
    prefix="LANTERN_RT_SPLIT_SITE "
    if arm not in SPLIT_MODES:return prefix not in text
    master,lumen,sun=mode
    pattern=prefix+rf"name=(\w+) master={master} lumen={lumen} sun={sun} lights=[1-9]\d* fog={fog_state(arm)[0]}"
    return re.findall(pattern,text)==list(SITES) and text.count(prefix)==len(SITES)

def attest_scene(text,job,engine,commands,twin,hardware,shade,mode=None,arm=""):
    injection,_=fog_state(arm)
    master,lumen,sun=mode or (hardware,hardware,0)
    if not native_integrity(text,job,engine,commands) or re.search(r"LANTERN_ROUTE command=\S+ ok=0",text):return None
    if re.search(r"Invalid material .* used on Nanite static mesh|Default Material will be used in game|missing usage flag",text):return None
    pattern=r"RADIANCE_STATE phase=startup capable=1 saved_hw=(\d) active_hw=(\d) master_cvar=(\d) saved_lumen=(\d) lumen_cvar=(\d) gi=(\d) reflections=(\d) gi_quality=(\d+) reflection_quality=(\d+) saved_sun=(\d) sun=(\d)"
    read=re.findall(pattern,text)
    if len(read)!=1 or tuple(map(int,read[0][:7]))!=(master,master,master,lumen,lumen,lumen,lumen) or min(map(int,read[0][7:9]))<2 or tuple(map(int,read[0][9:]))!=(sun,sun):return None
    # Both arms preserve virtual sunlight and the original atmospheric rays.
    if not re.search(rf"RADIANCE_DEVICE allowed=1 requested={master} enabled={master} sun={sun} lumen={lumen} lighting={'[01]' if hit_lighting(arm) else '0'} fog={injection} safe=0",text):return None
    pbr=r"LANTERN_PBR floor_albedo_srgb=1 floor_normal_srgb=0 floor_orh_srgb=0 cliff_albedo_srgb=1 cliff_normal_srgb=0 cliff_orh_srgb=0 .* encoding=1 channels=1"
    if bool(re.search(pbr,text))!=twin:return None
    if twin and shade==23:
        eye=re.findall(r"LANTERN_EYE f=\d+ current=(\d) .*requested_max=4.00 actual_ev=([.\d]+) shadow_delta=([.\d]+)",text)
        if not eye or not any(int(current)==1 for current,_,_ in eye):return None
        if any(float(ev)>4.0001 or float(delta)>.0801 for _,ev,delta in eye):return None
    elif "LANTERN_EYE " in text:return None
    ecology="LANTERN_GROUND_ECOLOGY policy=habitat_litter_scan_composite_v3 control=1 min_scan_share=.42 source_pbr=1"
    if job.get("lantern_private",{}).get("ground_ecology_derived") and ((ecology in text)!=twin):return None
    if not twin and ecology in text:return None
    organic="LANTERN_GROUND_ORGANIC policy=habitat_organic_scan_composite_v4 control=1 textures=9 min_scan_share=.42"
    expected_organic=twin and job.get("lantern_private",{}).get("ground_organic_derived") is True
    organic_names={n for n,p in re.findall(r"LANTERN_ORGANIC_TEXTURE name=(\S+) actual=(\S+)",text) if p==f"/Game/Foundry/OrganicStudy/T_{n}.T_{n}"}
    expected_names={"Lh"+t+k for t in ("Moss","Leaf","Needle") for k in ("Base","Normal","ORH")}
    if (organic in text)!=expected_organic or organic_names!=(expected_names if expected_organic else set()):return None
    finish="LANTERN_GROUND_ORGANIC_FINISH policy=habitat_organic_duff_finish_v5 control=1 late_coverage_cap=.88"
    if (finish in text)!=(twin and job.get("lantern_private",{}).get("ground_organic_finish") is True):return None
    glade="LANTERN_GROUND_ORGANIC_GLADE policy=habitat_organic_glade_finish_v6 control=1 late_coverage_cap=.94"
    if (glade in text)!=(twin and job.get("lantern_private",{}).get("ground_organic_glade") is True):return None
    upland="LANTERN_GROUND_ORGANIC_UPLAND policy=habitat_organic_upland_finish_v7 control=1 late_coverage_cap=.94"
    if (upland in text)!=(twin and job.get("lantern_private",{}).get("ground_organic_upland") is True):return None
    if not native_litter_binding_attested(text,twin,job.get("lantern_private",{}).get("ground_organic_finish") is True):return None
    opaque_grass=set(re.findall(r"LANTERN_GRASS_OPAQUE_SLOT mesh=(\S+) slot=\d+ original=\S+ runtime=/Game/Foundry/RuntimeFoliage/MI_LanternGrassOpaque\.MI_LanternGrassOpaque source_alpha=1 actual_blend=0 two_sided=1",text))
    if job.get("lantern_private",{}).get("grass_opaque_derived") and twin:
        if len(opaque_grass)!=17 or not meadow_materials_attested(text):return None
    if not twin and opaque_grass:return None
    sites=re.findall(r"LANTERN_SITE name=(\w+) twin=([01]) xyz=([-.,\d]+) camera=([-.,\d]+) FOV=([.\d]+)",text)
    if [s[0] for s in sites]!=list(SITES) or any(int(s[1])!=int(twin) for s in sites):return None
    if "VALLEY_GENESIS recipe=8 digest=845b1ddb" not in text:return None
    return {s[0]:s[2:] for s in sites}


def same_sites(a,b):
    if set(a)!=set(b):return False
    for name,after in b.items():
        before=a[name]
        if tuple(before[1:])!=tuple(after[1:]):return False
        if max(abs(x-y) for x,y in zip(map(float,before[0].split(",")),map(float,after[0].split(","))))>(5. if name=="Ground" else .05):
            return False
    return True


def phase(job,engine,project,arm,attempt):
    from Performance.Governor.Handoff import wait_for_phase
    name,twin,hardware,shade=arm
    tag=f"{job['id']:03}-EditorLighting-{name}-{attempt}"
    profile=private_path(engine.ROOT/"Tests",engine.ROOT/"Tests"/f"BookRoute-LanternLighting-{name}-{job['id']}-{attempt}")
    log=private_path(engine.LOG,engine.LOG/(tag+".log"))
    process=private_path(engine.LOG,engine.LOG/(tag+".process.log"))
    signal=private_path(engine.LOG,engine.LOG/(tag+".yield"))
    if any(x.exists() for x in (profile,log,process,signal)):raise RuntimeError("Fresh private lighting evidence required")
    engine.player_window();engine.preflight();require_job(job,engine,True)
    mode=render_mode(job,name,hardware,twin)
    # Use only a generated disposable profile. Unreal standalone editor builds
    # may resolve either WindowsEditor or Windows platform config.
    for platform in ("WindowsEditor","Windows"):
        folder=profile/"Saved"/"Config"/platform;folder.mkdir(parents=True)
        (folder/"GameUserSettings.ini").write_text(config(hardware,shade).replace(f"Lumen={hardware}\n",f"Lumen={mode[1]}\n").replace("Sun=0\n",f"Sun={mode[2]}\n").replace("Fog=0\n",f"Fog={fog_state(name)[0]}\n"),encoding="utf-8")
    commands,frame=route(twin)
    args=[engine.UE/"Engine/Binaries/Win64/UnrealEditor.exe",project,job["map"],"-game","-NoLiveCoding","-NoAutoRecompile","-NoP4","-NoRestoreOpenAssets",
          *(["-LanternAspenTrial"] if twin and (job.get("lantern_private") or {}).get("aspen_trial") else []),
          *(["-LanternQualifiedWindPreview"] if twin and job.get("ray_roster_matched_diagnostic") else []),
          *regular_skin_args(job,name,twin,hardware),
          *cohort_args(job,name,twin,hardware),
          *exact_proxy_args(job,name,twin,hardware),
          *(["-LanternRTSplitModes"] if name in SPLIT_MODES else []),
          *surface_args(name),
          "-GenesisPackageSmoke","-LanternTwinSmoke","-LanternLightingReadback","-WaymarkTest","-BookRoute","-CoveMenuReview","-unattended","-RenderOffscreen","-NoSound","-SaveToUserDir",
          f"-UserDir={profile}",f"-abslog={log}","-NoSplash","-Windowed","-ForceRes","-ResX=1600","-ResY=900","-Deterministic","-fps=24",
          f"-seconds={frame//24+12}",f"-ExecCmds=DisableAllScreenMessages,CsvProfile FRAMES={frame+10}{surface_console(name)}","-csvExecCmds="+commands]
    env={**os.environ,"UNWRITTEN_REVIEW_ROOT":str(engine.ROOT),"UNWRITTEN_SMOKE_SIGNAL":str(signal)}
    started=time.monotonic()
    with process.open("xb") as out:
        child=engine.start_phase(args,out,env=env)
        def renew():
            engine.preflight();require_job(job,engine,True)
            if time.monotonic()-started>360:raise TimeoutError("Lighting comparison exceeded bounded deadline")
        try:code,overlap=wait_for_phase(child,lambda:engine.playing(review_pid=child.pid),lambda:signal.touch(exist_ok=False),renew)
        except Exception:
            signal.touch(exist_ok=True)
            try:child.wait(timeout=15)
            except subprocess.TimeoutExpired:
                if child.poll() is None:child.terminate();child.wait(timeout=10)
            raise
    row=dict(arm=name,status="BLOCKED",runtime="editor_game",profile=str(profile),log=str(log),process=str(process),exit=code)
    if code==75 or overlap:row["status"]="YIELDED";return row
    if code!=0 or not log.is_file():return row
    text=log.read_text(encoding="utf-8",errors="replace")
    sites=attest_scene(text,job,engine,commands,twin,hardware,shade,mode,name)
    if sites is None or not regular_skin_attested(text,name=="TwinRegularSkinHardware") or not regular_proxy_sites_attested(text,name=="TwinRegularSkinHardware") or not cohort_attested(text,name) or not exact_proxy_attested(text,bool(job.get("ray_exact_proxy_diagnostic")),name) or not mode_sites_attested(text,name,mode) or not surface_sites_attested(text,name):return row
    images=sorted((profile/"Saved"/"Screenshots").rglob("*.png"),key=lambda f:f.stat().st_mtime_ns)
    if len(images)!=len(SITES):raise RuntimeError("Expected exact seven real scene captures")
    row["sites"]=sites;row["log_sha256"]=digest(log)
    row["scene_linear_diagnostic"]=read_scene_samples(text)
    row["images"]={site:{"path":str(file),"sha256":digest(file),"stats":image_stats(file,site)} for site,file in zip(SITES,images)}
    row["status"]="MEASURED_DIAGNOSTIC" if name in SURFACE_MODES else ("PASS" if actual_pixels_supported(row["images"]) else "FAIL")
    return row


def qualify_editor(job,engine):
    """Call inside established full editor gate; does not publish or launch packages."""
    if job.get("editor_flight_gate") is not True or not job.get("lantern_private"):raise RuntimeError("Full private editor candidate required")
    require_job(job,engine,True)
    expected=subprocess.check_output(["git","show",job["sha"]+":Tools/LanternLightingQualification.py"])
    if Path(__file__).read_bytes().replace(b"\r\n",b"\n")!=expected:raise RuntimeError("Lighting runner differs from queued source")
    project,identity=editor_identity(job,engine)
    attempt=str(time.time_ns())
    report=engine.LOG/f"{job['id']:03}-EditorLighting-{attempt}.json"
    proof=dict(status="BLOCKED",id=job["id"],sha=job["sha"],runtime="editor_game",publication_authority=False,identity=identity,results=[])
    try:
        for arm in ARMS:
            if editor_identity(job,engine)!=(project,identity):raise RuntimeError("Editor identity changed")
            row=phase(job,engine,project,arm,attempt);proof["results"].append(row);engine.write(report,proof)
            if row["status"] in ("BLOCKED","YIELDED"):proof["status"]=row["status"];return proof
        rows=proof["results"]
        if not all(same_sites(rows[0]["sites"],row["sites"]) for row in rows):raise RuntimeError("Native camera/terrain match failed")
        if editor_identity(job,engine)!=(project,identity):raise RuntimeError("Editor identity changed after comparison")
        arms={row["arm"]:row["images"] for row in rows}
        before=arms["TwinHardware"];after=arms["TwinHardwareEye4"]
        proof["hw_eye_difference"]={name:{field:after[name]["stats"][field]-before[name]["stats"][field] for field in ("luma_p50","black_fraction","white_fraction","pale_neutral_fraction")} for name in SITES}
        proof["severe_shadow_regressions"]={
            "software":severe_shadow_regressions(arms["ControlSoftware"],arms["TwinSoftware"]),
            "hardware":severe_shadow_regressions(arms["ControlHardware"],before),
            "hardware_eye4":severe_shadow_regressions(arms["ControlHardware"],after)}
        proof["status"]="PASS" if all(row["status"]=="PASS" for row in rows) and not any(proof["severe_shadow_regressions"].values()) else "FAIL"
        proof["visual_review_required"]=True
        proof["scope"]="Exact matched scene evidence and severe clipping red flag; not visual taste approval"
        return proof
    except (OSError,RuntimeError,ValueError,AssertionError,KeyError) as exc:
        proof["error"]=str(exc);return proof
    finally:engine.write(report,proof)

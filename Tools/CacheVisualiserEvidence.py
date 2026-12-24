"""Native Lumen mode-0 cache overlays, never a visual/release pass."""
import re,math
from PIL import Image
import numpy as np
SITES=("Dense","Clearing")
# Normal atmosphere first, then remove fog purely for cache diagnostic.
STATES=((0,1),(0,0),(5,0),(8,0),(12,0),(13,0))
LABELS=("ActualAtmosphere","SurfaceNoFog","CacheCoverage","Albedo","Direct","Indirect")
COUNTS=("master","hw","visible","visible_df","visible_lumen","visible_direct","visible_rt","exact","exact_df","exact_lumen","exact_hidden","exact_no_depth","exact_no_rt","exact_card","exact_indirect_hidden","exact_no_hidden_shadow","exact_no_collision","missing")
def route(snapshot=False):
    rows=["205:Genesis.BookRoute LanternValleys","410:Genesis.BookRoute LanternTwin","528:Genesis.BookRoute LanternResume"]
    if snapshot:rows.extend(("650:Genesis.BookRoute LanternSkyCaptureStart","900:Genesis.BookRoute LanternSkyCaptureRead"))
    for i,site in enumerate(SITES):
        frame=940+740*i
        rows.extend((f"{frame}:r.Lumen.Visualize 0",f"{frame+1}:r.Fog 1",f"{frame+2}:r.VolumetricFog 1",f"{frame+3}:Genesis.BookRoute LanternSite{site}"))
        # Native view settles at least 72 frames after each overlay change.
        t=frame+180
        rows.append(f"{t}:Shot")
        t+=1;rows.extend((f"{t}:r.Fog 0",f"{t+1}:r.VolumetricFog 0"))
        t+=72;rows.append(f"{t}:Shot")
        for mode in (5,8,12,13):
            t+=1;rows.append(f"{t}:r.Lumen.Visualize {mode}")
            t+=72;rows.append(f"{t}:Shot")
    last=t+1
    rows.extend((f"{last}:r.Lumen.Visualize 0",f"{last+1}:r.Fog 1",f"{last+2}:r.VolumetricFog 1"))
    if snapshot:rows.append(f"{last+3}:Genesis.BookRoute LanternSkyCaptureRestore")
    return ",".join(rows),last+3 if snapshot else last+2
def images_stats(file):
    with Image.open(file) as im:
        if im.size!=(1600,900):raise ValueError("Native overlay resolution mismatch")
        a=np.asarray(im.convert("RGB").crop((320,200,1280,770)),dtype=np.float32)/255.
    y=a@np.array((.2126,.7152,.0722),dtype=np.float32)
    # Coverage overlay marks cache misses pink. This fixed crop chromatic
    # fraction is an image indicator, not a renderer's exact mesh-card count.
    pink=(a[:,:,0]>.55)&(a[:,:,2]>.38)&(a[:,:,0]-a[:,:,1]>.24)&(a[:,:,2]-a[:,:,1]>.18)
    return {"luma_p05":float(np.percentile(y,5)),"luma_p50":float(np.median(y)),
            "luma_p95":float(np.percentile(y,95)),"black_fraction":float(np.mean(y<.025)),
            "pink_fraction_indicator":float(np.mean(pink)),
            "rgb_mean":[float(a[:,:,i].mean()) for i in range(3)]}
def actual_rows(text,hw,carrier,transport=False,snapshot=False,adaptive=1):
    if "LANTERN_SW_DF_BLOCKED" in text:raise ValueError("Exact private assembly SDF missing / invalid")
    pattern=r"LANTERN_CACHE_SITE name=(\w+) "+" ".join(n+r"=(\d+)" for n in COUNTS)
    sites={n:dict(zip(COUNTS,map(int,v))) for n,*v in re.findall(pattern,text)}
    if list(sites)!=list(SITES) or text.count("LANTERN_CACHE_SITE ")!=len(SITES):
        raise ValueError("Missing exact native SDF proxy sites")
    for row in sites.values():
        n=row["visible"]
        if row["master"]!=1 or row["hw"]!=hw or not n or row["missing"] or row["visible_direct"]!=n or row["visible_rt"]!=n:
            raise ValueError("Actual native visual ensemble/renderer changed")
        if hw==0 and row["visible_df"]!=row["visible_lumen"]:
            raise ValueError("Unexpected software skeletal Lumen representation")
        if carrier:
            z=row["exact"]
            if z!=8922 or any(row[x]!=z for x in COUNTS if x.startswith("exact_")):
                raise ValueError("Actual SDF carrier not exact hidden indirect-only representation")
        elif any(row[x] for x in COUNTS if x=="exact" or x.startswith("exact_")):
            raise ValueError("Unexpected auxiliary carrier")
    if carrier:
        authored=re.findall(r"LANTERN_SW_DF_CARRIER source=(\S+) asset=(\S+) count=(\d+) poses=([0-9a-f]+) valid_df=1",text)
        if sum(int(x[2]) for x in authored)!=8922:raise ValueError("Exact actual assembly-registration count mismatch")
        for source,asset,count,pose in authored:
            expected="SM_RT_"+source.rsplit(".",1)[-1]
            if not asset.startswith("/Game/Foundry/LanternRTProxy/") or asset.rsplit(".",1)[-1]!=expected or not int(count)>0:
                raise ValueError("Unexpected exact source assembly dependency")
    extra={}
    if transport:
        names=("depth_capability","explicit_depth_off","no_custom_depth","actual_cards","card_instances")
        rx=r"LANTERN_CACHE_EXPLICIT name=(\w+) "+" ".join(n+r"=(\d+)" for n in names)
        extra={n:dict(zip(names,map(int,v))) for n,*v in re.findall(rx,text)}
        if list(extra)!=list(SITES):raise ValueError("Missing explicit actual visibility/card readbacks")
        for row in extra.values():
            z=8922 if carrier else 0
            if any(row[k]!=z for k in ("depth_capability","explicit_depth_off","no_custom_depth")) or row["actual_cards"]>z:
                raise ValueError("Actual depth-only/custom-depth isolation failed")
            # A valid distance field with zero real cards is a measured
            # material-cache gap, not fabricated card coverage.
            if row["card_instances"]<row["actual_cards"]:raise ValueError("Invalid actual card count")
    views={};current=None
    coords={}
    for line in text.splitlines():
        site=re.search(r"LANTERN_SITE name=(\w+) twin=1 xyz=([-.,\d]+) camera=([-.,\d]+) FOV=([.\d]+)",line)
        if site:
            current=site[1];coords[current]=site.groups()[1:];views[current]=[]
        v=re.search(r"LANTERN_CACHE_VIEW frame=(\d+) visualizer=(\d+) hw=(\d+) hit=(\d+) viz_hit=(\d+) override=(\d+) gi=(\d+) fog=(\d+) volume=(\d+)",line)
        if current and v:
            _,mode,h,l,vis,over,gi,fog,volume=map(int,v.groups())
            if h!=hw or l!=0 or vis!=0 or over not in (0,1) or gi!=1:raise ValueError("Unsafe/nonmatching actual renderer mode")
            if fog==volume and ((mode,fog) in STATES):
                if not views[current] or views[current][-1]!=(mode,fog):views[current].append((mode,fog))
    for site in SITES:
        if site not in views or tuple(views[site][:len(STATES)])!=STATES:
            raise ValueError("Actual rendered overlay states incomplete")
    if list(coords)!=list(SITES):raise ValueError("Native camera mismatch")
    result={"sites":coords,"actual_sdf_proxy_states":sites,"actual_rendered_overlay_states":views}
    if transport:
        result["actual_explicit_visibility_and_cards"]=extra
        result["sky_snapshot"]=sky_capture(text,snapshot)
        result["exposure"]=exposure_readback(text,adaptive)
    return result
def inspect(text,hw,carrier,files,**kw):
    result=actual_rows(text,hw,carrier,**kw)
    if len(files)!=len(SITES)*len(STATES):raise ValueError("Exact overlay screenshot count required")
    result["visualization"]={site:{label:images_stats(img) for label,img in zip(LABELS,files[i*len(STATES):(i+1)*len(STATES)])}
                             for i,site in enumerate(SITES)}
    result["status"]="MEASURED_DIAGNOSTIC";result["release_eligible"]=False
    return result

def sky_capture(text,snapshot):
    rows=re.findall(r"LANTERN_CACHE_SKY name=(\w+) intensity=([\d.]+) indirect=([\d.]+) realtime=(\d+) shadow=(\d+) effective_realtime=(\d+) processed_texture=(\d+)",text)
    if [x[0] for x in rows]!=list(SITES):raise ValueError("Missing actual sky readbacks")
    if any(int(x[3])!=int(not snapshot) or int(x[4])!=1 or int(x[5])!=int(not snapshot) or (snapshot and int(x[6])!=1) for x in rows):
        raise ValueError("Actual skylight mode/shadow differs")
    if not snapshot:return {"mode":"real_time_gpu","cpu_sh_not_active":True,"sites":rows}
    dc=re.findall(r"LANTERN_SKY_SNAPSHOT sampled_dc=([-.\deE+]+),([-.\deE+]+),([-.\deE+]+) processed=1",text)
    if len(dc)!=1 or "LANTERN_SKY_SNAPSHOT start realtime=0" not in text or "LANTERN_SKY_SNAPSHOT restored=1" not in text:
        raise ValueError("Native capture snapshot not sampled/restored")
    rgb=list(map(float,dc[0]))
    if not all(math.isfinite(x) and x>=0 for x in rgb):raise ValueError("Invalid actual SH coefficients")
    return {"mode":"captured_scene_snapshot","irradiance_dc":rgb,"nonzero":any(x>0 for x in rgb),"sites":rows}

def exposure_readback(text,adaptive):
    current=None;rows={s:[] for s in SITES}
    for line in text.splitlines():
        s=re.search(r"LANTERN_SITE name=(\w+)",line)
        if s:current=s[1]
        m=re.search(r"LANTERN_CACHE_EXPOSURE frame=(\d+) visualizer=(\d+) fog=(\d+) quality=(\d+) pre=([-.\deE+]+) last_exposure=([-.\deE+]+) adaptive_shadow=(\d+) show_eye=(\d+) bias=([-.\deE+]+) physical=(\d+) aperture=([-.\deE+]+) shutter=([-.\deE+]+) iso=([-.\deE+]+)",line)
        if m and current in rows and m[2]=="0" and m[3]=="0":
            p,v=float(m[5]),float(m[6])
            manual=tuple(float(m[i]) for i in (9,10,11,12,13))
            if m[4]!="0" or m[8]!="0" or int(m[7])!=adaptive or not all(math.isfinite(x) for x in (p,v,*manual)) or p<=0 or v<0:
                raise ValueError("Actual manual exposure or adaptive shadow readback invalid")
            rows[current].append((p,v,manual))
    if any(len(v)<2 for v in rows.values()):raise ValueError("Missing settled no-fog exposure samples")
    return {s:{"pre":v[-1][0],"last_exposure":v[-1][1],"last_exposure_available":v[-1][1]>0,
               "manual_settings":v[-1][2],"show_eye":False,"samples":len(v),
               "stable":all(abs(p-v[-1][0])<max(.001,v[-1][0]*.01) and abs(e-v[-1][1])<max(.001,v[-1][1]*.01) and manual==v[-1][2] for p,e,manual in v[-2:])} for s,v in rows.items()}

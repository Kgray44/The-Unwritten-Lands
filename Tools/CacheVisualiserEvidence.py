"""Native Lumen mode-0 cache overlays, never a visual/release pass."""
import re,math
from PIL import Image
import numpy as np
SITES=("Dense","Clearing")
# Normal atmosphere first, then remove fog purely for cache diagnostic.
STATES=((0,1),(0,0),(5,0),(8,0),(12,0),(13,0))
LABELS=("ActualAtmosphere","SurfaceNoFog","CacheCoverage","Albedo","Direct","Indirect")
COUNTS=("master","hw","visible","visible_df","visible_lumen","visible_direct","visible_rt","exact","exact_df","exact_lumen","exact_hidden","exact_no_depth","exact_no_rt","exact_card","exact_indirect_hidden","exact_no_hidden_shadow","exact_no_collision","missing")
def route():
    rows=["205:Genesis.BookRoute LanternValleys","410:Genesis.BookRoute LanternTwin","528:Genesis.BookRoute LanternResume"]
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
    return ",".join(rows),last+2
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
def actual_rows(text,hw,carrier):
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
    return {"sites":coords,"actual_sdf_proxy_states":sites,"actual_rendered_overlay_states":views}
def inspect(text,hw,carrier,files):
    result=actual_rows(text,hw,carrier)
    if len(files)!=len(SITES)*len(STATES):raise ValueError("Exact overlay screenshot count required")
    result["visualization"]={site:{label:images_stats(img) for label,img in zip(LABELS,files[i*len(STATES):(i+1)*len(STATES)])}
                             for i,site in enumerate(SITES)}
    result["status"]="MEASURED_DIAGNOSTIC";result["release_eligible"]=False
    return result

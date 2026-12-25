"""Offline strict actual atmosphere source/owner evidence; no screenshot or weather truth claim."""
import math,re
def req(ok,why):
    if not ok:raise ValueError(why)
def rows(raw,marker):
    out=[]
    for line in raw.splitlines():
        if marker+" " not in line:continue
        q=re.findall(r"([a-z_][a-z_0-9]*)=([^\s]+)",line.split(marker+" ",1)[1]);d=dict(q)
        req(q and len(q)==len(d),"Malformed actual "+marker);out.append(d)
    return out
def vec(s):return tuple(map(float,s.split(",")))
def scales(src,actual,factor):
    for k in ("mie_scatter","mie_absorb"):
        q,r=map(float,(src[k],actual[k]));req(math.isfinite(q) and math.isfinite(r) and q>=0 and r>=0 and abs(q*factor-r)<=1e-8,"Actual aerosol concentration "+k)
    req(float(src["mie_scatter"])>0,"Actual nonzero authored aerosol")
    ignore={"stage","frame","mie_scatter","mie_absorb"}
    req({k:v for k,v in src.items()if k not in ignore}=={k:v for k,v in actual.items()if k not in ignore},"Actual unrelated atmosphere field changed")
def inspect(raw,arm):
    req(arm in ("baseline","clear65")and not re.search(r"STUDIO_AEROSOL rejected|STUDIO_COVERAGE FAIL|Fatal error|GPU Crashed|Failed to compile Material",raw,re.I),"Actual aerosol diagnostic rejected or device failure")
    req("Using Highest Feature Level of D3D12: SM6" in raw and "RADIANCE_DEVICE allowed=1 requested=1 enabled=1 sun=0 lumen=1 lighting=0 fog=0 safe=0" in raw,"Actual HWGI/VSM cached mode0 missing")
    sources=rows(raw,"STUDIO_AEROSOL_SOURCE");before=[z for z in sources if z["stage"]=="AuthoredBefore"]
    req(len(before)==1,"Exactly one actual authored atmosphere")
    before=before[0]
    req(vec(before["sky_factor"])==vec(before["sky_aerial_factor"])==(1.,1.,1.) and float(before["aerial_distance"])==1. and before["cooked_luts"]=="0","Actual neutral art controls/dynamic LUT path required")
    req(all(math.isfinite(float(before[k])) for k in ("rayleigh_scale","rayleigh_height","mie_g","mie_height","ozone_scale","radius_km","atmosphere_km","multi","fog_contribution","aerial_start")),"Actual atmosphere properties invalid")
    req(float(before["rayleigh_scale"])>0 and 0<=float(before["mie_g"])<1 and float(before["mie_height"])>0 and float(before["atmosphere_km"])>0,"Actual physical atmosphere invalid")
    factor=.65 if arm=="clear65"else 1.
    acts=rows(raw,"STUDIO_AEROSOL");admits=[q for q in acts if "admitted"in q];releases=[q for q in acts if "owned"in q]
    req(len(admits)==1 and admits[0]["admitted"]=="1" and admits[0]["arm"]==arm and float(admits[0]["factor"])==factor and admits[0]["weather_measured"]=="0" and abs(float(admits[0]["fixed_ev"])+4.614979)<1e-5,"Actual private aerosol admission")
    req(len(releases)==1 and releases[0]["owned"]==releases[0]["restored"]=="1","Actual owned restoration missing")
    stages=rows(raw,"STUDIO_AEROSOL_STAGE");names={"HanamiStation"+str(i)for i in range(5)}
    req({q["stage"]for q in stages}==names and all(q["ready"]==q["actual_capture"]=="1" for q in stages),"Actual all five atmosphere stages")
    live=[q for q in sources if q["stage"]!="AuthoredBefore"]
    req(len(live)==len(stages)and {(q["stage"],q["frame"])for q in live}=={(q["stage"],q["frame"])for q in stages},"Actual matched source/config readback frames")
    for q in live:scales(before,q,factor)
    render=rows(raw,"STUDIO_AEROSOL_RENDER")
    req(len(render)>=12 and all(all(q[k]=="1"for k in ("atmosphere","sky_cvar","direct","gi","sky","fog","hwgi","vsm","fixed"))and q["mode"]=="0"and abs(float(q["ev"])+4.614979)<.0001 for q in render),"Actual continuously matched main render-family atmosphere and exposure")
    weather=rows(raw,"STUDIO_LIGHT_CLIMATE")
    req({q["stage"]for q in weather}==names and all(float(q["rain"])==float(q["wet"])==0. for q in weather),"Actual dry source weather not observed")
    lights={}
    for label in ("KEY","SKY","FOG","GRADE"):
        rr=rows(raw,"STUDIO_LIGHT_"+label)
        req({q["stage"]for q in rr}==names,"Actual physical light owner stages "+label)
        clean=lambda q:tuple(sorted((k,v)for k,v in q.items()if k!="frame"))
        lights[label]=sorted(set(clean(q)for q in rr))
    return dict(status="ACTUAL_AEROSOL_CONFIGURATION_PENDING_MATCHED_VISUAL",arm=arm,authored={k:v for k,v in before.items()if k not in ("stage","frame")},factor=factor,
                actual_stage_count=len(stages),actual_render_family_count=len(render),actual_light=lights,
                actual_sky_lower=sorted(set((q["sky_lower_black"],q["lower_rgb"])for q in stages)),actual_cloud_flags=sorted({q["clouds"]for q in render}),
                actual_wind=sorted({q["wind"]for q in weather}),weather_measured=False,release_eligible=False)
def matched(control,trial):
    req(control["arm"]=="baseline" and trial["arm"]=="clear65" and control["authored"]==trial["authored"],"Actual matched atmospheric source identity")
    for k in ("actual_light","actual_sky_lower","actual_cloud_flags","actual_wind"):req(control[k]==trial[k],"Actual unrelated owner changed "+k)
    return dict(status="ACTUAL_MATCHED_AEROSOL_CONFIGURATION_CAMERA_AND_PIXEL_REVIEW_PENDING",actual_sky_capture_radiance_not_assumed_equal=True,weather_calibrated=False,physical_radiance_claim=False,release_eligible=False)

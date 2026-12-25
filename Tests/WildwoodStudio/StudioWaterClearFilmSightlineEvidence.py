"""Strict offline actual Rosewater clear-film pair. No render or bed pixel claim."""
import math,re
from pathlib import Path
import GroundEcologyV3Evidence as E
from StudioShaftPhaseEvidence import actual_raw_at,near_rows
from PIL import Image,ImageStat

def fields(text):
    q=re.findall(r"([a-z_][a-z_0-9]*)=([^\s]+)",text);d=dict(q);E.req(q and len(q)==len(d),"Malformed actual sightline row");return d
def rows(data,marker):
    return [fields(line.split(marker+" ",1)[1]) for line in data.splitlines() if marker+" " in line]
def indexed(data,marker):
    r=rows(data,marker);E.req(len(r)==3 and [int(q["index"]) for q in r]==[0,1,2],"Exact three native "+marker);return r
def geometry(g,index):
    E.req(all(g[k]=="1" for k in ("dry_capsule","actual_ground","actual_water","air_collision_clear","water_collision_clear","raster_visibility_pending")),"Actual native contact missing")
    vals={k:float(g[k]) for k in ("surface_depth_m","bed_depth_m","path_m","air_cos","water_cos","water_error_cm","bed_error_cm","capsule_floor_gap_cm")}
    E.req(all(math.isfinite(v) for v in vals.values()) and int(g["triangle"])>=0,"Actual numerical geometry invalid")
    a,w=vals["air_cos"],vals["water_cos"];sd,bd,travel=vals["surface_depth_m"],vals["bed_depth_m"],vals["path_m"]
    E.req(0<a<=1 and 0<w<=1 and abs(math.sqrt(max(0,1-a*a))/1.333-math.sqrt(max(0,1-w*w)))<=1e-5,"Snell law actual ray inconsistent")
    E.req(0<=vals["water_error_cm"]<=1.5 and 0<=vals["bed_error_cm"]<=1.5 and -1.5<=vals["capsule_floor_gap_cm"]<=4.5 and abs(travel*w-bd)<.015,"Native source geometry disagreement")
    if index==0:E.req(.08<=sd<=.25 and .08<=bd<=.40 and a>=.66,"Actual shallow near-normal absent")
    elif index==1:E.req(.08<=sd<=.25 and .08<=bd<=.40 and .10<=a<=.40,"Actual shallow grazing absent")
    else:E.req(sd>=2 and bd>=2 and .08<=a<=.40,"Actual deep grazing absent")
    eye,surface,bed=map(E.vec,(g["eye"],g["surface"],g["bed"]))
    E.req(abs((eye[2]-surface[2])/math.dist(eye,surface)-a)<1e-6 and abs((surface[2]-bed[2])*0.01-bd)<1e-5 and abs(math.dist(surface,bed)*.01-travel)<1e-5,"Actual world-point ray mismatch")
    return vals

def inspect(raw,profile,source,stamp,arm,weather):
    data=Path(raw).read_text(errors="strict");profile=Path(profile)
    E.req(arm in ("Original","Clear") and weather in ("calm","breeze") and "GENESIS_BUILD Studio "+stamp+" revision="+source in data and "LogExit: Exiting." in data and not re.search(r"STUDIO_CLEAR_FILM_SIGHTLINE_HOLD|STUDIO_COVERAGE FAIL|Fatal error|GPU Crashed|DXGI_ERROR_DEVICE_(?:HUNG|REMOVED)|Failed to compile Material",data,re.I),"Actual native route failed")
    E.req("Using Highest Feature Level of D3D12: SM6" in data and "RADIANCE_DEVICE allowed=1 requested=1 enabled=1 sun=0 lumen=1 lighting=0 fog=0 safe=0" in data,"Actual HWGI/VSM mode0 not active")
    E.req(rows(data,"STUDIO_CLEAR_FILM_SIGHTLINE_PLAN")==[dict(normal="1",grazing="1",deep="1",planner_only="1")] and rows(data,"STUDIO_CLEAR_FILM_SIGHTLINE_END")==[dict(frames="3",actual_geometry="1",raster_review_pending="1",release="0")],"Actual planner/terminal geometry witness incomplete")
    out={"world":E.one(data,r"STUDIO_WORLD ready=1 (.+)"),"arm":arm,"weather":weather,"views":[]}
    geometry_rows=indexed(data,"STUDIO_CLEAR_FILM_SIGHTLINE_GEOMETRY");frame_rows=indexed(data,"STUDIO_CLEAR_FILM_SIGHTLINE_FRAME");complete=indexed(data,"STUDIO_CLEAR_FILM_SIGHTLINE_COMPLETE")
    expected="/Game/UnwrittenLands/Environment/"+("M_RiverOutlet" if arm=="Original" else "M_StudioInlandWaterClearFilmStudy")
    mesh=rows(data,"STUDIO_HYDRAULIC_MESH");E.req(len(mesh)==1 and mesh[0]["material"]==expected+"."+expected.rsplit("/",1)[1] and mesh[0]["inland_uv"]=="1" and mesh[0]["flow_solved"]=="0","Actual water source package")
    out["mesh"]={k:v for k,v in mesh[0].items() if k!="material"}
    volumes=rows(data,"STUDIO_CLEAR_FILM_VOLUME")
    E.req(len(volumes)==4 and {v["stage"] for v in volumes}=={"Bind",*["CoverageClearFilmSightline"+str(i) for i in range(3)]},"Actual independent volume readback")
    for v in volumes:E.req(v["ready"]=="1" and v["arm"]==arm and v["actual"]==expected+"."+expected.rsplit("/",1)[1] and E.vec(v["scatter_per_cm"])==(.00012,.00038,.00044) and E.vec(v["absorb_per_cm"])==(.0033,.0016,.0011) and float(v["phase"])==.12 and float(v["seabed"])==1 and v["flow_solved"]=="0","Actual volume parity")
    wind=rows(data,"STUDIO_WATER_WEATHER_WITNESS");target=(0.,0.) if weather=="calm"else(3.,1.)
    E.req(len(wind)==3 and all(z["requested"]==weather and z["actual_owner"]=="1" and math.dist(tuple(map(float,z["wind_owner"].split(","))),target)<=.001 for z in wind),"Actual fixed owner wind")
    for i,(g,f,c) in enumerate(zip(geometry_rows,frame_rows,complete)):
        vals=geometry(g,i);frame=int(f["frame"]);name="ClearFilmSightline"+str(i);stage="Coverage"+name
        E.req(int(c["request_frame"])==frame<int(c["complete_frame"]) and f["fov"]=="60" and math.dist(E.vec(f["eye"]),E.vec(g["eye"]))<=.1,"Actual capture/eye identity")
        px=tuple(map(float,f["surface_pixel"].split(",")));E.req(len(px)==2 and all(math.isfinite(x) for x in px) and math.dist(px,(640.,360.))<=2.,"Actual water-surface target not centered")
        shot={"frame":frame,"eye":E.vec(f["eye"]),"rotation":E.vec(f["aim"])}
        ready=rows(data,"STUDIO_CAPTURE_READY");E.req(any(z["stage"]==stage and 0<=frame-int(z["frame"])<=2 and all(z[k]=="0"for k in("assets","shaders","compiling")) and z["editor_manager"]=="1" and int(z["streak"])>=8 for z in ready),"Actual settled native frame")
        eyes=near_rows(data,"STUDIO_TRANSPORT_EYE",frame)
        E.req(all(z["fixed"]=="1" and abs(float(z["fixed_ev"])+4.614979)<=1e-4 and all(z[k]=="1" for k in ("direct","gi","diffuse","sky","fog")) for z in eyes),"Actual fixed renderer transport")
        evidence=actual_raw_at(data,shot)
        render=E.one(data,r"STUDIO_LIGHT_STAGE stage="+stage+r" frame=\d+ profile=baseline gi_method=(\S+) lumen_diffuse=(\S+) hardware_lumen=(\S+) vsm=(\S+) volumetric=(\S+) fog=(\S+)")
        E.req(tuple(map(float,render))==(1.,1.,1.,1.,1.,1.),"Actual per-view HWGI/VSM/fog transport")
        light={k:E.one(data,r"STUDIO_LIGHT_"+k+r" stage="+stage+r" frame=\d+ (.+)")for k in("KEY","SKY","FOG","GRADE")}
        E.req(fields(light["FOG"])["volume"]=="1","Actual volumetric component disabled")
        climate=E.one(data,r"STUDIO_LIGHT_CLIMATE stage="+stage+r" time=([^ ]+) (.+)")[1]
        tex=E.textures(data,name,"V1")
        path=profile/"Saved/Screenshots"/("StudioClearFilmSightline"+str(i)+".png");im=E.image(path)
        E.req(im["bytes"]==int(c["bytes"]),"Actual completed screenshot bytes")
        with Image.open(path)as pic:E.req(max(ImageStat.Stat(pic.convert("RGB")).stddev)>1.,"Actual Lit raster blank")
        out["views"].append(dict(geometry=g,physical=vals,frame=f,complete=c,light=light,climate=climate,textures=tex,raw_scene=evidence,image=im))
    E.req(len({v["image"]["sha256"]for v in out["views"]})==3,"Duplicate actual views")
    return out

def matched(a,b):
    E.req(a["arm"]=="Original" and b["arm"]=="Clear" and a["weather"]==b["weather"] and a["world"]==b["world"] and a["mesh"]==b["mesh"],"Actual same world/mesh/weather")
    for x,y in zip(a["views"],b["views"]):
        E.req({k:v for k,v in x["geometry"].items()if k!="capsule_floor_gap_cm"}=={k:v for k,v in y["geometry"].items()if k!="capsule_floor_gap_cm"} and x["light"]==y["light"] and x["climate"]==y["climate"]and x["textures"]==y["textures"],"Actual physical depth/optical owner differs")
        for k in ("eye","aim"):E.req(math.dist(E.vec(x["frame"][k]),E.vec(y["frame"][k]))<=.02,"Actual same camera "+k)
    return {"status":"ACTUAL_MATCHED_ROSEWATER_GEOMETRIC_OPTICAL_PAIR_PENDING_PIXEL_REVIEW","submerged_bed_visibility_proven":False,"renderer_exact_snell_claim":False,"gust_advance_proven":False,"flow_solved":False,"release_eligible":False}

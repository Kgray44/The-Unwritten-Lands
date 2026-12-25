"""Additional strict matched native relief proof, not a replacement for full8.

Caller must independently qualify exact same DLL, native full8 geography,
material-only 15 texture bindings/residency, fixed actual weather/EV, shader
settled captures and save isolation. This records genuinely registered
geometry and exact matched camera/terrain; no photographic quality claim.
"""
import re
import math

MATERIAL="/Game/Foundry/StudioTerrain/DuffBeds/MI_WildwoodStudioGroundDuffBeds.MI_WildwoodStudioGroundDuffBeds"
SOURCE="bc9dcd8268ce59af84a054e71f0a47dc63ca7735"
CAP=32
TRIANGLES=102400


def require(ok,msg):
    if not ok:
        raise ValueError(msg)


def fields(line):
    return dict(re.findall(r"([A-Za-z_0-9]+)=([^\s]+)",line))


def inspect(log,stages,trial):
    admitted=0
    live={}
    positions={}
    ready={}
    views={}
    captures=set()
    rejected=retired=registered=0
    pending=None
    end=0
    for line in log.splitlines():
        if "STUDIO_PHOTOGRAPHIC_RELIEF_" not in line and "STUDIO_CAPTURE_READY " not in line:
            continue
        f=fields(line)
        if "STUDIO_PHOTOGRAPHIC_RELIEF_ADMISSION " in line:
            require(trial and not admitted and f["source_sha1"].lower()==SOURCE and int(f["bytes"])==8388608 and
                f["material"]==MATERIAL and f["source_relative"]=="1" and float(f["authored_max_m"])==.018 and
                int(f["near_cap"])==CAP and int(f["triangle_cap"])==TRIANGLES and f["physical_terrain_mutation"]=="0","exact source field admission")
            admitted+=1
        elif "STUDIO_PHOTOGRAPHIC_RELIEF_CONTROL " in line:
            require(not trial and not admitted and f["exact_material"]==MATERIAL and f["source_geometry"]=="0","control material only")
            admitted+=1
        elif "STUDIO_PHOTOGRAPHIC_RELIEF_PATCH " in line:
            key=f["id"]
            p=tuple(float(f[x]) for x in ("x_m","y_m","envelope_m2","max_rise_m"))
            n=int(f["triangles"])
            require(trial and admitted==1 and pending is None and key not in live and all(map(math.isfinite,p)) and
                .30<=p[2]<=1.440001 and 0<p[3]<=.018001 and 0<n<=3200,"bounded real patch record")
            old=(p,n,f["parent"],f["parent_kind"])
            require(key not in positions or positions[key]==old,"stable repeated patch identity")
            positions[key]=old
            pending=(key,n)
        elif "STUDIO_PHOTOGRAPHIC_RELIEF_CANDIDATE " in line:
            require(pending is not None and int(f["patches"])==1 and int(f["triangles"])==pending[1]
                    and 0<int(f["vertices"])<=1681 and f["native_vertex_seats"]==f["vertices"] and
                    f["actual_component"]==f["no_collision"]==f["no_navigation"]==f["exact_buffer"]=="1" and
                    0<=float(f["max_native_seat_delta_cm"])<=.4 and f["exact_material"]==MATERIAL,"actual registered native buffer proof")
            live[pending[0]]=pending[1]
            pending=None
            registered+=1
            require(len(live)<=CAP and sum(live.values())<=TRIANGLES,"actual near resident cap")
        elif "STUDIO_PHOTOGRAPHIC_RELIEF_REJECT " in line:
            require(trial and f["native_registered"]=="0","rejection not registered")
            rejected+=1
        elif "STUDIO_PHOTOGRAPHIC_RELIEF_RETIRE " in line:
            require(f["id"] in live,"retire actual live ID")
            live.pop(f["id"])
            retired+=1
            require(int(f["remaining"])==len(live),"actual retirement count")
        elif "STUDIO_PHOTOGRAPHIC_RELIEF_RESIDENCY " in line:
            stage=f["stage"]
            require(admitted==1 and f["physical_owner_unchanged"]=="1" and pending is None and
                    int(f["resident"])==len(live) and int(f["triangles"])==sum(live.values()) and
                    int(f["registered_total"])==registered and int(f["rejected_total"])==rejected and int(f["retired_total"])==retired,"actual residency consistency")
            if f["ready"]==f["settled"]==f["verified_buffers"]=="1":
                ready[stage]=dict(resident=len(live),triangles=sum(live.values()),ids=sorted(live))
        elif "STUDIO_PHOTOGRAPHIC_RELIEF_VIEW " in line:
            stage=f["stage"]
            values=tuple(float(v) for k in ("location_cm","rotation_deg") for v in f[k].split(","))+(float(f["fov"]),)
            require(len(values)==7 and all(map(math.isfinite,values)) and f["geometry"].startswith("Studio03Hydraulic_") and f["trial"]==str(int(trial)),"actual physical view")
            views[stage]=(f["geometry"],values)
        elif "STUDIO_CAPTURE_READY " in line:
            if f.get("stage") in stages and f.get("shaders")==f.get("assets")==f.get("compiling")=="0" and int(f.get("streak",0))>=8:
                stage=f["stage"]
                require(stage in ready and stage in views,"matched view not physically sampled before actual capture")
                captures.add(stage)
        elif "STUDIO_PHOTOGRAPHIC_RELIEF_END " in line:
            require(not live and int(f["resident"])==0 and int(f["registered_total"])==registered and
                int(f["retired_total"])==retired and int(f["rejected_total"])==rejected,"actual component retirement at teardown")
            end+=1
    require(admitted==1 and pending is None and captures==set(stages) and end==1,"complete real native relief scope")
    if trial:
        require(registered>0 and any(ready[s]["resident"]>0 for s in stages),"no actual visible-area resident geometry")
    else:
        require(not positions and not registered and not rejected,"control geometry mutation")
    return dict(trial=trial,stages={s:dict(ready[s],geometry=views[s][0],camera=views[s][1]) for s in stages},
                unique_registered=len(positions),registered=registered,retired=retired,rejected=rejected,release_eligible=False)


def matched(control,trial):
    require(not control["trial"] and trial["trial"] and control["stages"].keys()==trial["stages"].keys(),"exact matched arms")
    rows={}
    for stage,a in control["stages"].items():
        b=trial["stages"][stage]
        require(a["geometry"]==b["geometry"] and a["resident"]==0,"unchanged physical geometry")
        delta=[abs(x-y) for x,y in zip(a["camera"],b["camera"])]
        require(max(delta[:3])<=.01 and max(delta[3:])<=.001,"camera position/rotation/FOV mismatch")
        rows[stage]=dict(actual_resident=b["resident"],actual_triangles=b["triangles"],camera_max_cm=max(delta[:3]),
                         camera_rotation_fov_max=max(delta[3:]),geometry=b["geometry"])
    return dict(status="MATCHED_ACTUAL_RELIEF_GEOMETRY_PENDING_VISUAL_PERFORMANCE_REVIEW",stages=rows,
                release_eligible=False,optical_acceptance=False)

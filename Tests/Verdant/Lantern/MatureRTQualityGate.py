"""Read-only acceptance for a single private dedicated RT quality candidate.

A representation improvement is not a lighting, wind, runtime VRAM, or release
qualification. Reject rather than hide false/missing hits or fidelity regressions.
"""
from math import isfinite
CAP_TRIANGLES=40000
TARGET_TRIANGLES=20000
CAP_CPU_BYTES=64*1024*1024

def rows(data):
    if not data.get("measured"):raise ValueError("actual geometry unmeasured")
    values={(r["axis"],r["role"]):r for r in data["rows"]}
    if len(values)!=len(data["rows"]) or set(values)!={(axis,role) for axis in range(5) for role in ("bark","foliage","decoration","union")}:
        raise ValueError("actual whole+stem ray scopes incomplete")
    for r in values.values():
        s,c,e,m,h=(r[k] for k in ("source_hits","candidate_hits","extra_occluding_samples","missing_source_samples","shared_hits"))
        if not all(isinstance(v,int) and 0<=v<=1024 for v in (s,c,e,m,h)) or h+m!=s or h+e!=c:
            raise ValueError("actual hit accounting inconsistent")
        if h:
            if not all(isfinite(r[k]) and r[k]>=0 for k in ("mean_bidirectional_first_hit_delta_cm","max_bidirectional_first_hit_delta_cm")):
                raise ValueError("actual first-hit depth invalid")
    return values

def aggregate(rs):
    n=sum(r["shared_hits"] for r in rs)
    return dict(source=sum(r["source_hits"] for r in rs),actual=sum(r["candidate_hits"] for r in rs),
                extra=sum(r["extra_occluding_samples"] for r in rs),missing=sum(r["missing_source_samples"] for r in rs),
                mean_depth=(sum(r["mean_bidirectional_first_hit_delta_cm"]*r["shared_hits"] for r in rs if r["shared_hits"])/n if n else None),
                max_depth=max((r["max_bidirectional_first_hit_delta_cm"] for r in rs if r["shared_hits"]),default=None))
def err(r):return r["extra"]+r["missing"]

def evaluate(g,configuration,author_seconds):
    failures=[]
    if not g.get("representation_complete") or not g.get("source_geometry_verified"):raise ValueError("full actual source and candidate representation required")
    if g["actual_source_ray_count"]!=5120 or g["actual_instances"]!=906 or g["expanded_source_triangles"]!=34705751:
        raise ValueError("exact whole and stem source scope changed")
    if not all(g.get(k) is True for k in ("quality_exact_root_and_nanite_settings","quality_same_raster_fallback","quality_dedicated_proxy","quality_requested")):
        failures.append("exact root/raster/dedicated proxy gate")
    if (configuration.get("status")!="CONFIGURED" or g.get("quality_bias")!=0 or configuration["foliage_bias"]!=0 or configuration["requested_target_triangles"]!=TARGET_TRIANGLES or
            g.get("quality_builder_input_triangles")!=configuration["actual_builder_input_triangles"] or
            abs(g.get("quality_fraction",-1)-configuration["requested_fraction"])>1e-6):
        failures.append("unapproved bias or triangle target")
    baseline=g["rt_proxy_lods"][0];quality=g["quality_rt_proxy_lods"][0]
    if not g.get("rt_proxy_uses_render_lods") or baseline.get("triangles")!=2403 or not baseline.get("rt_and_raster_same_cpu_buffers"):
        raise ValueError("actual prior RT alias/triangle baseline changed")
    if not quality.get("measured"):raise ValueError("dedicated RT LOD0 not actually measured")
    base,trial=rows(baseline),rows(quality)
    if any(base[key]["source_hits"]!=trial[key]["source_hits"] for key in base):
        raise ValueError("source ray denominators changed")
    count=quality["triangles"]
    if not 2403<count<=CAP_TRIANGLES:failures.append("bounded LOD0 triangle count")
    cpu_bytes=quality["cpu_position_buffer_bytes"]+quality["cpu_index_buffer_bytes"]
    serialized_bytes=quality["serialized_buffer_bytes"]+quality["serialized_offline_bvh_bytes"]
    if not 0<cpu_bytes<=CAP_CPU_BYTES or serialized_bytes>CAP_CPU_BYTES:
        failures.append("bounded observed CPU/serialized bytes")
    if not isfinite(author_seconds) or not 0<author_seconds<=300:failures.append("bounded author time")
    metrics={}
    for role,axes in (("union",range(3)),("bark",range(3)),("foliage",range(3)),("root_stem_bark",(3,4))):
        key="bark" if role=="root_stem_bark" else role
        a,b=aggregate([base[(i,key)] for i in axes]),aggregate([trial[(i,key)] for i in axes])
        metrics[role]={"baseline":a,"candidate":b}
        if not a["source"] or not b["source"]:failures.append(role+" source unmeasured");continue
        if b["extra"]>a["extra"] or b["missing"]>a["missing"]:
            failures.append(role+" missed or false hits regressed")
        if role=="union" and err(b)>.75*err(a):failures.append("union hit error improvement under25pct")
        if a["mean_depth"] is None or b["mean_depth"] is None or b["mean_depth"]>a["mean_depth"] or b["max_depth"]>a["max_depth"]:
            failures.append(role+" first-hit depth regressed/unmeasured")
        if role=="union" and a["mean_depth"] is not None and b["mean_depth"] is not None and b["mean_depth"]>.75*a["mean_depth"]:
            failures.append("union mean depth improvement under25pct")
        for axis in axes:
            ra,rb=base[(axis,key)],trial[(axis,key)]
            if rb["extra_occluding_samples"]+rb["missing_source_samples"]>ra["extra_occluding_samples"]+ra["missing_source_samples"]:
                failures.append(role+" axis "+str(axis)+" hit error regressed")
    return {"qualified_geometry_only":not failures,"failures":failures,"metrics":metrics,"candidate_triangles":count,
            "actual_cpu_position_index_bytes":cpu_bytes,"actual_serialized_proxy_bvh_bytes":serialized_bytes,
            "author_seconds":author_seconds,"quality_lod0_only":True,"native_gpu_vram_qualified":False,"actual_instanced_skeletal_rt_qualified":False,
            "rendered_lighting_qualified":False,"release_eligible":False}

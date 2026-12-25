"""Private-source wind interoperability qualification contract, not a renderer.
Consumes actual readbacks supplied by future isolated native/asset audits.
No hardcoded vendor path, guessed hierarchy, phase, or unloaded seasonal asset.
"""
from dataclasses import dataclass
import math
CARDINAL_POSES=8
PACKED_OFFSET_MAX=(1<<22)-2
STUDIO_LIMIT=PACKED_OFFSET_MAX//2
def require(x,msg):
    if not x:raise ValueError(msg)
def finite(v):
    return isinstance(v,(int,float)) and math.isfinite(v)
def vec(v):
    require(len(v)==3 and all(finite(x) for x in v),"Actual finite 3D source witness")
    return tuple(v)
@dataclass(frozen=True)
class DynamicAsset:
    exact_asset:str
    native_bones:int
    unique_animation_slots:int
    native_metadata_bones:int
    native_enabled:bool
    native_assembly:bool
    native_skeleton:bool
    source_graph_runtime_safe:bool
    source_material_runtime_safe:bool
    active_min_slots:int
def dynamic_roster(rows):
    """Existing parametric GPU shared roster compatibility, not optical pass.
    A force-pool asset can be structurally genuine yet incompatible with the
    presently proven mode-0 Studio contract; do not silently set min slots=0.
    """
    transforms=hierarchy=object_space=0;seen=set()
    for r in rows:
        require(r.exact_asset and r.exact_asset not in seen,"Exact distinct admitted source mesh")
        seen.add(r.exact_asset)
        require(r.native_enabled and r.native_assembly and r.native_skeleton and r.source_graph_runtime_safe and r.source_material_runtime_safe,"Actual native source/mesh/material graph pending")
        require(0<r.native_bones<=65535 and r.native_metadata_bones==r.native_bones,"Actual native metadata/rig count mismatch")
        require(r.active_min_slots>=0 and r.unique_animation_slots==CARDINAL_POSES+r.active_min_slots,"Exact installed DynamicWind unique animation slot equation")
        require(r.unique_animation_slots==CARDINAL_POSES,"Existing cardinal mode-0 Studio provider cannot admit nonzero active pool")
        transforms+=2*r.native_bones*r.unique_animation_slots
        hierarchy+=r.native_bones;object_space+=10*r.native_bones
        require(max(transforms,hierarchy,object_space)<=STUDIO_LIMIT,"Actual shared Studio transform offset reserve exceeded")
    return dict(sources=len(seen),transforms=transforms,hierarchy=hierarchy,object_space=object_space,mode=0,metadata_compatible=True,local_per_instance_force_qualified=False,actual_motion=False)
@dataclass(frozen=True)
class PivotElement:
    index:int
    parent:int
    pivot_cm:tuple
    axis:tuple
    # Semantic role must come from actual material/mesh source association;
    # depth alone cannot identify wood, leaf or petal.
    kind:str
def pp_hierarchy(elements,active_vertex_elements,actual_decoder_verified,actual_uv_lookup_verified,material_hierarchy_levels,source_root_count=1):
    """Validate actual authored decoded topology, not decode unknown texture.
    Supports self-root PP2 ancestry only; other encodings need their own
    explicitly verified decoder, never guessed conversion.
    """
    require(actual_decoder_verified and actual_uv_lookup_verified,"Actual authored pivot/index texture decode and mesh UV lookup missing")
    require(1<=material_hierarchy_levels<=4 and source_root_count>=1,"Actual supported material hierarchy levels")
    table={}
    for e in elements:
        require(e.index>=0 and e.index not in table and e.parent>=0,"Distinct actual element index")
        vec(e.pivot_cm);a=vec(e.axis);require(abs(math.sqrt(sum(x*x for x in a))-1)<=.03,"Actual unit source axis")
        require(e.kind in ("wood","leaf","petal","other","unknown"),"Actual semantic source type")
        table[e.index]=e
    active=set(active_vertex_elements)
    require(active and active<=set(table),"Actual vertexâ†’hierarchy mapping")
    roots=set();reached=set();depth={}
    for i in active:
        chain=[];cur=i
        while True:
            require(cur in table and cur not in chain,"Actual cyclic or missing parent")
            chain.append(cur);reached.add(cur)
            parent=table[cur].parent
            if cur==parent:roots.add(cur);break
            cur=parent
        require(len(chain)<=material_hierarchy_levels,"Authored geometry exceeds actually enabled material hierarchy")
        depth[i]=len(chain)
    require(len(roots)==source_root_count,"Actual root roster differs")
    wood=[e for e in table.values() if e.index in active and e.kind=="wood" and e.index not in roots]
    # Distinct woody child limbs, not merely many petals sharing one pivot.
    branches=[e for e in wood if e.parent in roots]
    require(len(branches)>=2 and len({tuple(e.pivot_cm) for e in branches})>=2,"Independent woody branch source not established")
    return dict(active_elements=len(active),retained_ancestors=len(reached),roots=len(roots),max_depth=max(depth.values()),direct_wood_branch_count=len(branches),actual_motion=False,actual_shared_wind=False)
def match_motion_material(original,trial,allowed_wind_controls):
    """Parameter values are typed actual readback from exact material graph.
    Reject any pigment/normal/transmission/opacity change by a wind adapter.
    """
    require(original.keys()==trial.keys(),"Actual typed material parameter schema differs")
    protected=("base","parent_graph","textures","static_switches","vectors","scalars")
    require(all(k in original for k in protected),"Actual material graph controls incomplete")
    for k in original:
        if k not in ("vectors","scalars"):
            require(original[k]==trial[k],"Material graph/PBR or texture changed by wind owner")
            continue
        require(original[k].keys()==trial[k].keys(),"Parameter roster changed")
        for name in original[k]:
            if original[k][name]!=trial[k][name]:
                require((k,name) in allowed_wind_controls,"Unapproved non-wind parameter changed")
    return True
def wind_readback(actual_velocity_mps,adapter_velocity_mps,actual_owner_time,adapter_owner_time,physical_units,source_direction_calibrated):
    """Shared physical sample, not a synthetic amplitude or actor sway."""
    a=vec(actual_velocity_mps);b=vec(adapter_velocity_mps)
    require(physical_units=="m/s" and source_direction_calibrated,"Actual graph wind mapping/units unqualified")
    require(finite(actual_owner_time) and finite(adapter_owner_time) and abs(actual_owner_time-adapter_owner_time)<=.05,"Actual shared atmosphere clock mismatch")
    require(math.dist(a,b)<=.03,"Actual owner wind vector differs from adapter")
    return True

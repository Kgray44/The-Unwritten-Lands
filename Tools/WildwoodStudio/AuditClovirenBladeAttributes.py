"""Read-only native audit for original full Cloviren blade authoring attributes.
Never saves assets, never enables a derivative or claims actual WPO motion."""
import hashlib
import json
import os
from pathlib import Path
import unreal as u

def sha(p):
    with p.open("rb") as f:
        return hashlib.file_digest(f,"sha256").hexdigest()
def digest(v):
    return hashlib.sha256(json.dumps(v,sort_keys=True,separators=(",",":"),allow_nan=False).encode()).hexdigest()
def req(x,reason):
    if not x:raise RuntimeError(reason)
R=Path(r"D:\UnwrittenLands"); E=R/"Evidence"; STAGE=R/"StudioVendorGrassRootGraph01"
PLAN=E/"studio-fab-grass-root-graph-01-plan.json"
PART=E/"studio-cloviren-full-blade-partition-01.json"
OUT=E/"studio-cloviren-blade-attributes-01-raw.json"
req(os.environ.get("UNWRITTEN_CLOVIREN_BLADE_ATTRIBUTE_AUDIT")=="1","Review-only native mode")
req(Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()==STAGE,"Exact private source audit stage")
req(sha(PLAN)==os.environ.get("UNWRITTEN_CLOVIREN_BLADE_PLAN_SHA") and sha(PART)=="f635fd345500f3142e469de00ffa03bd630ac4e01088535a520bb15c0a8eaf23","Actual unchanged plan and exact source partition")
req(not OUT.exists(),"Fresh independent readback")
plan=json.loads(PLAN.read_bytes());part=json.loads(PART.read_bytes())
def verify():
    for row in plan["files"]:
        p=STAGE/row["path"];req(p.is_file() and p.resolve()==p and sha(p)==row["sha256"],"Original staged package changed")
    req({p.relative_to(STAGE).as_posix() for p in (STAGE/"Content").rglob("*") if p.is_file()}=={row["path"] for row in plan["files"]},"Exact existing source-stage closure")
verify()
lib=u.MaterialEditingLibrary;query=u.GeometryScript_MeshQueries
def vec(x):
    return [float(x.x),float(x.y),float(x.z)]
def corners(rows,cls,fn):
    v=[x for x in rows if isinstance(x,cls)]
    req([x for x in rows if isinstance(x,bool)]==[True] and len(v)==3,"Actual source triangle attribute validity")
    return [fn(x) for x in v]
def basis(rows):
    v=[x for x in rows if isinstance(x,u.GeometryScriptTriangle)]
    if [x for x in rows if isinstance(x,bool)]!=[True] or len(v)!=3:
        return None
    return [[vec(x.get_editor_property("vector"+str(i))) for i in range(3)] for x in v]
def mesh_audit(spec):
    mesh=u.load_asset(spec["package"]);req(isinstance(mesh,u.StaticMesh),"Actual original static mesh")
    req(mesh.get_material(0).get_path_name()==spec["material"],"Exact original single material slot")
    dm=u.DynamicMesh();options=u.GeometryScriptCopyMeshFromAssetOptions(apply_build_settings=False,request_tangents=True,use_build_scale=False)
    lod=u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.SOURCE_MODEL,lod_index=0)
    result=u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(mesh,dm,options,lod,False)
    req(u.GeometryScriptOutcomePins.SUCCESS in result,"Actual native original source copy")
    n=(getattr(query,"get_num_triangle_i_ds",None) or getattr(query,"get_num_triangle_ids"))(dm);req(n==spec["triangles"],"Exact actual source triangle count")
    has_colors=bool(query.get_has_vertex_colors(dm));geometry=[];attribute_rows=[];missing_tangent=0
    for i in range(n):
        p=corners(query.get_triangle_positions(dm,i),u.Vector,vec)
        normals=corners(query.get_triangle_normals(dm,i),u.Vector,vec)
        uv=corners(query.get_triangle_u_vs(dm,0,i),u.Vector2D,lambda v:[float(v.x),float(v.y)])
        # Same exact corner digest as the prior topology witness.
        geometry.append([{"p":p[j],"normal":normals[j],"uv":[uv[j]]} for j in range(3)])
        tangent=basis(query.get_triangle_normal_tangents(dm,i))
        if tangent is None:missing_tangent+=1
        colors=corners(query.get_triangle_vertex_colors(dm,i),u.LinearColor,lambda v:[float(v.r),float(v.g),float(v.b),float(v.a)]) if has_colors else None
        attribute_rows.append({"tangent_basis":tangent,"colors":colors})
    req(digest(geometry)==spec["source_corner_sha256"],"Exact previously verified source corner stream")
    req(missing_tangent in (0,n),"Partial original tangent data cannot approve authoring")
    return {"package":spec["package"],"triangles":n,"source_corner_sha256":digest(geometry),
            "source_attributes_sha256":digest(attribute_rows),"source_has_vertex_colors":has_colors,
            "native_tangent_triangles":n-missing_tangent,"source_attribute_rows":attribute_rows,
            "original_cpu_access":mesh.get_editor_property("allow_cpu_access")}
rows=[mesh_audit(s) for s in part["sources"]]
material=u.load_asset(part["sources"][0]["material"]);parent=material
while isinstance(parent,u.MaterialInstance):parent=parent.get_editor_property("parent")
req(isinstance(parent,u.Material),"Actual original material")
nodes={};queue=[parent];seen=set();unknown=[];uv_users=[];custom=[]
while queue:
    asset=queue.pop();path=asset.get_path_name()
    if path in seen:continue
    seen.add(path);req(len(seen)<150,"Bounded actual recursive material function closure")
    if isinstance(asset,u.Material):exprs=lib.get_material_expressions(asset)
    elif isinstance(asset,u.MaterialFunction):exprs=lib.get_material_function_expressions(asset)
    else:unknown.append({"function":path,"class":asset.get_class().get_name()});continue
    req(len(exprs)>0,"Exact complete original material/function expression inventory")
    entries=[]
    for x in exprs:
        typ=x.get_class().get_name();row={"class":typ,"name":x.get_name()}
        if isinstance(x,u.MaterialExpressionTextureCoordinate):
            row["uv_index"]=int(x.get_editor_property("coordinate_index"))
            if row["uv_index"]>0:uv_users.append({"asset":path,**row})
        if isinstance(x,u.MaterialExpressionTextureSample):
            row["constant_uv_index"]=int(x.get_editor_property("const_coordinate"))
            if row["constant_uv_index"]>0:uv_users.append({"asset":path,**row})
        if isinstance(x,u.MaterialExpressionCustom):
            row["code"]=str(x.get_editor_property("code"));custom.append({"asset":path,"class":typ,"name":x.get_name(),"code":row["code"]})
        if isinstance(x,u.MaterialExpressionMaterialFunctionCall):
            fn=x.get_editor_property("material_function");req(fn,"Actual function call target");row["function"]=fn.get_path_name();queue.append(fn)
        entries.append(row)
    nodes[path]=entries
customized=int(parent.get_editor_property("num_customized_u_vs"));maximum=float(parent.get_editor_property("max_world_position_offset_displacement"))
verify()
result={"status":"ACTUAL_ORIGINAL_SOURCE_FULL_ATTRIBUTES_AND_GRAPH_PENDING_MANUAL_UV_WPO_REVIEW",
        "actual_source_rows":rows,"original_master":parent.get_path_name(),"material_function_graphs":nodes,
        "nonzero_explicit_uv_users":uv_users,"custom_hlsl":custom,"unresolved_functions":unknown,
        "original_customized_uv_count":customized,"original_max_wpo_displacement_cm":maximum,
        "source_unchanged":True,"derivative_authored":False,"native_wind_verified":False,"release_eligible":False}
with OUT.open("x",encoding="utf8") as f:json.dump(result,f,separators=(",",":"))
u.log("STUDIO_CLOVIREN_BLADE_ATTRIBUTE_AUDIT COMPLETE source_meshes=2 material_assets="+str(len(nodes))+" explicit_nonzero_uv="+str(len(uv_users))+" custom="+str(len(custom))+" unresolved="+str(len(unknown))+" author=0")

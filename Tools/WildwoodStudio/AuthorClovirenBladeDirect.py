"""Private duplicate-only Cloviren blade ordinal and preserved WPO author/fresh.
No owner activation; exact source corner/normal/tangent/color/UV0 proof required."""
import hashlib,json,os
from collections import Counter
from pathlib import Path
import unreal as u
R=Path(r"D:\UnwrittenLands");E=R/"Evidence";STAGE=R/"StudioClovirenBladeDirectAuthor02"
PLAN=E/"studio-cloviren-blade-author-02-plan.json"
AUTHOR=E/"studio-cloviren-blade-author-02-native.json";FRESH=E/"studio-cloviren-blade-author-02-fresh.json";DIAG=E/"studio-cloviren-blade-author-02-reexport-diagnostic.json"
PART=E/"studio-cloviren-full-blade-partition-01.json"
ATTR=E/"studio-cloviren-blade-attributes-01-raw.json";RAW=E/"studio-fab-grass-root-graph-01-raw.json"
PREFIX="/Game/UnwrittenLands/Environment/ClovirenBladeConforming"
MASTER=PREFIX+"/M_StudioClovirenBladeConform";INSTANCE=PREFIX+"/MI_StudioClovirenBladeConform"
MESHES=[PREFIX+"/SM_StudioClovirenShortBladeConform",PREFIX+"/SM_StudioClovirenShortMidBladeConform"]
PHASE=os.environ.get("UNWRITTEN_CLOVIREN_BLADE_AUTHOR_PHASE")
def req(x,m):
    if not x:raise RuntimeError(m)
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def canonical(x):return json.dumps(x,sort_keys=True,separators=(",",":"),allow_nan=False).encode()
def digest(x):return hashlib.sha256(canonical(x)).hexdigest()
def read(p):return json.loads(p.read_bytes())
def create(p,x):
    with p.open("x",encoding="utf8") as f:json.dump(x,f,separators=(",",":"))
req(PHASE in ("author","fresh") and Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()==STAGE,"Exact dedicated author stage")
req(sha(PLAN)==os.environ.get("UNWRITTEN_CLOVIREN_BLADE_AUTHOR_PLAN_SHA"),"Exact reviewed plan")
plan=read(PLAN);req(sha(PART)==plan["partition_sha256"] and sha(ATTR)==plan["attribute_raw_sha256"] and sha(RAW)==plan["original_raw_sha256"],"Exact prior actual source evidence")
part=read(PART);attrs=read(ATTR);raw=read(RAW)
req(not attrs["nonzero_explicit_uv_users"] and not attrs["custom_hlsl"] and not attrs["unresolved_functions"] and attrs["original_customized_uv_count"]==0 and attrs["source_unchanged"],"Original graph actual UV1 is unused")
lib=u.MaterialEditingLibrary;editor=u.get_editor_subsystem(u.StaticMeshEditorSubsystem);EAL=u.EditorAssetLibrary
query=u.GeometryScript_MeshQueries
def set_prop(obj,names,value):
    for n in names:
        try:obj.set_editor_property(n,value);return True
        except Exception:pass
    return False
def prop(obj,names):
    for n in names:
        try:return obj.get_editor_property(n)
        except Exception:pass
    raise RuntimeError("Actual property unavailable "+str(names))
def originals():
    for row in plan["files"]:
        p=STAGE/row["path"];req(p.is_file() and sha(p)==row["sha256"],"Original copied bytes changed "+row["path"])
def new_files():
    base={x["path"] for x in plan["files"]};allp={p.relative_to(STAGE).as_posix() for p in (STAGE/"Content").rglob("*") if p.is_file()}
    return sorted(allp-base)
def expected_new():return sorted(["Content/"+p.removeprefix("/Game/")+".uasset" for p in [MASTER,INSTANCE,*MESHES]])
def v3(v):return [float(v.x),float(v.y),float(v.z)]
def values(row,cls,fn):
    v=[x for x in row if isinstance(x,cls)];req([x for x in row if isinstance(x,bool)]==[True] and len(v)==3,"Exact source triangle attribute")
    return [fn(x) for x in v]
def basis(row):
    v=[x for x in row if isinstance(x,u.GeometryScriptTriangle)]
    req([x for x in row if isinstance(x,bool)]==[True] and len(v)==3,"Actual complete source tangent basis")
    return [[v3(x.get_editor_property("vector"+str(i))) for i in range(3)] for x in v]
def mesh_copy(mesh):
    dm=u.DynamicMesh();opts=u.GeometryScriptCopyMeshFromAssetOptions(apply_build_settings=False,request_tangents=True,use_build_scale=False)
    result=u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(mesh,dm,opts,u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.SOURCE_MODEL,lod_index=0),False)
    req(u.GeometryScriptOutcomePins.SUCCESS in result,"Actual original/derivative source copy");return dm
def read_corners(dm,channels):
    n=(getattr(query,"get_num_triangle_i_ds",None)or getattr(query,"get_num_triangle_ids"))(dm);req(query.get_has_vertex_colors(dm),"Actual original vertex colors retained")
    rows=[];at=[];ordinals=[]
    for i in range(n):
        p=values(query.get_triangle_positions(dm,i),u.Vector,v3);norm=values(query.get_triangle_normals(dm,i),u.Vector,v3)
        uv=values(query.get_triangle_u_vs(dm,0,i),u.Vector2D,lambda a:[float(a.x),float(a.y)])
        b=basis(query.get_triangle_normal_tangents(dm,i));col=values(query.get_triangle_vertex_colors(dm,i),u.LinearColor,lambda a:[float(a.r),float(a.g),float(a.b),float(a.a)])
        rows.append([{"p":p[j],"normal":norm[j],"uv":[uv[j]]}for j in range(3)]);at.append({"tangent_basis":b,"colors":col})
        if channels==2:
            k=values(query.get_triangle_u_vs(dm,1,i),u.Vector2D,lambda a:[float(a.x),float(a.y)])
            req(all(q==k[0] for q in k) and k[0][1]==.625 and k[0][0]==int(k[0][0]) and 0<=k[0][0]<48,"Actual discrete same-blade UV1")
            ordinals.append(int(k[0][0]))
    return rows,at,ordinals
def canonical_faces(rows,at,ords):
    # No triangle reversal tolerated. Cyclic reindexing is valid; compare every
    # corner's original position/normal/UV0/tangent/bitangent/color exactly.
    out=Counter()
    for row,a,ordinal in zip(rows,at,ords):
        x=[{"corner":row[j],"basis":[a["tangent_basis"][k][j] for k in range(3)],"color":a["colors"][j]} for j in range(3)]
        rotations=[canonical(x[j:]+x[:j]) for j in range(3)]
        out[(min(rotations),ordinal)]+=1
    return out
def mismatch(old,oldat,oldord,new,newat,neword):
    # Exact independently counted fields; cyclic rotation only, never reverse.
    def field(rows,at,ords,slot):
        result=Counter()
        for tri,a,o in zip(rows,at,ords):
            corners=[]
            for j,c in enumerate(tri):
                item=[c["p"]]
                if slot=="normal":item.append(c["normal"])
                elif slot=="uv0":item.append(c["uv"])
                elif slot=="tangent":item.append(a["tangent_basis"][1][j])
                elif slot=="bitangent":item.append(a["tangent_basis"][2][j])
                elif slot=="basis_normal":item.append(a["tangent_basis"][0][j])
                elif slot=="color":item.append(a["colors"][j])
                elif slot=="ordinal":item.append(o)
                corners.append(item)
            result[min(canonical(corners[j:]+corners[:j])for j in range(3))]+=1
        return result
    result={}
    for slot in ("position","normal","uv0","tangent","bitangent","basis_normal","color","ordinal"):
        a=field(old,oldat,oldord,slot);b=field(new,newat,neword,slot)
        result[slot]={"missing_original_faces":sum((a-b).values()),"extra_derivative_faces":sum((b-a).values())}
    a=canonical_faces(old,oldat,oldord);b=canonical_faces(new,newat,neword)
    result["all"]={"missing_original_faces":sum((a-b).values()),"extra_derivative_faces":sum((b-a).values())}
    return result

def reexport_diagnostic(spec,mi):
    # Exact prior failed converter, unsaved scratch only. The previous receipt
    # and two already saved material packages stay immutable.
    source=u.load_asset(spec["package"]);target=PREFIX+"/SM_UnsavedReexportDiagnostic"
    scratch=EAL.duplicate_asset(spec["package"],target);req(isinstance(scratch,u.StaticMesh),"Unsaved diagnostic scratch")
    dm=mesh_copy(source);r,a,_=read_corners(dm,1);rr,aa,ord=source_rows(spec)
    req(r==rr and a==aa,"Exact original source before diagnostic conversion")
    api=u.GeometryScript_UVs;setnum=getattr(api,"set_num_u_v_sets",None) or getattr(api,"set_num_uv_sets",None) or getattr(api,"set_num_u_vs_ets",None);settri=getattr(api,"set_mesh_triangle_u_vs",None) or getattr(api,"set_mesh_triangle_uvs",None)
    req(callable(setnum) and callable(settri),"Actual prior converter UV APIs")
    setnum(dm,2)
    for i,ordinal in enumerate(ord):
        tri=u.GeometryScriptUVTriangle();v=u.Vector2D(float(ordinal),.625)
        req(all(set_prop(tri,(f"UV{j}",f"uv{j}",f"u_v{j}"),v) for j in range(3)),"Prior triangle UV fields")
        x=settri(dm,1,i,tri,i!=len(ord)-1);req(isinstance(x,tuple) and [z for z in x if isinstance(z,bool)]==[True],"Prior triangle ordinal write")
    pre,prea,preo=read_corners(dm,2)
    diag={"source":spec["package"],"stage_before_reexport":mismatch(rr,aa,ord,pre,prea,preo)}
    opts=u.GeometryScriptCopyMeshToAssetOptions(enable_recompute_normals=False,enable_recompute_tangents=False,enable_remove_degenerates=False,use_original_vertex_order=True,use_build_scale=True,replace_materials=False,emit_transaction=False)
    req(set_prop(opts,("GenerateLightmapUVs","generate_lightmap_u_vs","generate_lightmap_uvs"),getattr(u.GeometryScriptGenerateLightmapUVOptions,"DO_NOT_GENERATE_LIGHTMAP_U_VS",None) or getattr(u.GeometryScriptGenerateLightmapUVOptions,"DO_NOT_GENERATE_LIGHTMAP_UVS")),"Prior no generated UV")
    ret=u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm,scratch,opts,u.GeometryScriptMeshWriteLOD(lod_index=0),False);req(u.GeometryScriptOutcomePins.SUCCESS in ret,"Actual prior conversion reproduced")
    r,a,o=read_corners(mesh_copy(scratch),2);diag["stage_after_reexport"]=mismatch(rr,aa,ord,r,a,o)
    b=editor.get_lod_build_settings(scratch,0);req(set_prop(b,("use_full_precision_u_vs","use_full_precision_uvs"),True) and set_prop(b,("generate_lightmap_u_vs","generate_lightmap_uvs"),False),"Actual prior build settings")
    editor.set_lod_build_settings(scratch,0,b);scratch.set_material(0,mi)
    for name in ("positive_bounds_extension","negative_bounds_extension"):
        v=scratch.get_editor_property(name);scratch.set_editor_property(name,u.Vector(v.x,v.y,v.z+6.))
    r,a,o=read_corners(mesh_copy(scratch),2);diag["stage_after_prior_settings"]=mismatch(rr,aa,ord,r,a,o)
    diag.update(scratch_saved=False,source_unchanged=True)
    return diag

def make_id(cls,i):
    # UE FElementID has a BlueprintReadOnly IDValue. The Python native
    # struct constructor can initialize reflected value; verify every ID.
    for create_id in (lambda:cls(i),lambda:cls(id_value=i),lambda:cls()):
        try:
            obj=create_id()
            if int(prop(obj,("id_value","i_d_value","IDValue")))!=i:
                req(set_prop(obj,("id_value","i_d_value","IDValue"),i),"Native struct ID reflection")
            if int(prop(obj,("id_value","i_d_value","IDValue")))==i:return obj
        except Exception:pass
    raise RuntimeError("Native FTriangleID constructor not exposed; use direct C++ helper rather than conversion")

def direct_ordinal(mesh,spec):
    # Direct duplicate native cached MeshDescription, not DynamicMeshâ†’MeshDescription.
    # Add/remove scratch channel are the actual UE5.9 public commit operations.
    rr,aa,ord=source_rows(spec)
    owners={}
    for tri,k in zip(rr,ord):
        for c in tri:
            pos=tuple(round(x/.0001) for x in c["p"])
            req(pos not in owners or owners[pos]==k,"Exact one source blade for welded vertex")
            owners[pos]=k
    b=editor.get_lod_build_settings(mesh,0)
    req(set_prop(b,("use_full_precision_u_vs","use_full_precision_uvs"),True) and set_prop(b,("generate_lightmap_u_vs","generate_lightmap_uvs"),False),"Preserve original build settings except full UV precision/no lightmap overwrite")
    editor.set_lod_build_settings(mesh,0,b)
    req(editor.get_num_uv_channels(mesh,0)==1 and editor.add_uv_channel(mesh,0),"Actual native add UV1 and commit")
    md=mesh.get_static_mesh_description(0)
    req(md and md.get_triangle_count()==spec["triangles"],"Actual cached native original MeshDescription")
    ids={};triangles=0
    for i in range(spec["triangles"]*4):
        if triangles==spec["triangles"]:break
        tid=make_id(getattr(u,"TriangleID",None) or getattr(u,"TriangleId"),i)
        if not md.is_triangle_valid(tid):continue
        triangles+=1;vis=md.get_triangle_vertex_instances(tid);req(len(vis)==3,"Actual triangle vertex instances")
        assigned=[]
        for vi in vis:
            v=md.get_vertex_position(md.get_vertex_instance_vertex(vi));k=tuple(round(x/.0001) for x in v3(v))
            req(k in owners,"Actual MD vertex matches prior source blade")
            blade=owners[k];assigned.append(blade);n=int(prop(vi,("id_value","i_d_value","IDValue")))
            if n in ids:req(ids[n][1]==blade,"Shared actual vertex instance cannot cross blade")
            else:ids[n]=(vi,blade)
        req(len(set(assigned))==1,"Actual MD triangle belongs to exactly one blade")
    req(triangles==spec["triangles"] and len(ids)==md.get_vertex_instance_count(),"Complete actual original triangle and vertex-instance coverage")
    for vi,k in ids.values():
        orig_uv=md.get_vertex_instance_uv(vi,0);md.set_vertex_instance_uv(vi,u.Vector2D(float(k),.625),1)
        copy_uv=md.get_vertex_instance_uv(vi,0);v=md.get_vertex_instance_uv(vi,1)
        req(float(copy_uv.x)==float(orig_uv.x) and float(copy_uv.y)==float(orig_uv.y) and float(v.x)==float(k) and float(v.y)==.625,"Exact native vertex-instance UV1 only")
    req(editor.add_uv_channel(mesh,0),"Actual UE CommitMeshDescription via temporary extra UV2 insertion")
    req(editor.get_num_uv_channels(mesh,0)==3 and editor.remove_uv_channel(mesh,0,2),"Actual UE CommitMeshDescription via removal of temporary UV2")
    req(editor.get_num_uv_channels(mesh,0)==2,"Exactly two final source UV channels")
    return {"native_triangles":triangles,"native_vertex_instances":len(ids),"direct_mesh_description":True,"temporary_channel_removed":True}

def source_rows(spec):
    row=next(x for x in raw["rows"] if x["package"]==spec["package"])
    a=next(x for x in attrs["actual_source_rows"] if x["package"]==spec["package"])
    return row["actual_source"]["corners"],a["source_attribute_rows"],spec["triangle_to_blade"]
def graph(mat):
    result={}
    for n in lib.get_material_expressions(mat):
        names=list(lib.get_material_expression_input_names(n));parents=list(lib.get_inputs_for_material_expression(mat,n));outs=list(lib.get_input_node_output_names_for_material_expression(n))
        req(len(names)==len(parents)==len(outs),"Actual full source graph pin identity")
        result[n.get_name()]={"class":n.get_class().get_name(),"inputs":[[str(a),b.get_name() if b else None,str(c)] for a,b,c in zip(names,parents,outs)]}
    return result
def roots(mat):
    props=("MP_BASE_COLOR","MP_METALLIC","MP_SPECULAR","MP_ROUGHNESS","MP_NORMAL","MP_EMISSIVE_COLOR","MP_OPACITY","MP_OPACITY_MASK","MP_WORLD_POSITION_OFFSET","MP_SUBSURFACE_COLOR","MP_AMBIENT_OCCLUSION","MP_PIXEL_DEPTH_OFFSET")
    out={}
    for k in props:
        enum=getattr(u.MaterialProperty,k,None);req(enum is not None,"Actual material property "+k)
        n=lib.get_material_property_input_node(mat,enum);out[k]=n.get_name() if n else None
    return out
def effective(mi):
    out={}
    for k in ("scalar","vector","texture","static_switch"):
        names=getattr(lib,"get_"+k+"_parameter_names")(mi)
        getter=getattr(lib,"get_material_instance_"+k+"_parameter_value")
        for n in names:
            v=getter(mi,n)
            if isinstance(v,u.Object):v=v.get_path_name()
            if isinstance(v,u.LinearColor):v=[v.r,v.g,v.b,v.a]
            out[k+":"+str(n)]=v
    return out
def material_read(master,mi,original,orig_mi):
    old=graph(original);new=graph(master);oldroots=roots(original);newroots=roots(master)
    req(len(new)==len(old)+4 and all(new.get(k)==v for k,v in old.items()),"All original expression graph wires unchanged")
    req(all(newroots[k]==v for k,v in oldroots.items() if k!="MP_WORLD_POSITION_OFFSET"),"All non-WPO original roots unchanged")
    shader=lib.get_material_property_input_node(master,u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    req(isinstance(shader,u.MaterialExpressionAdd),"Exact derivative WPO add root")
    link=new[shader.get_name()]["inputs"];req(len(link)==2 and link[0][1]==oldroots["MP_WORLD_POSITION_OFFSET"],"Actual source WPO branch preserved")
    custom=next(n for n in lib.get_material_expressions(master) if n.get_name()==link[1][1])
    req(isinstance(custom,u.MaterialExpressionCustom) and custom.get_editor_property("code")==plan["hlsl"],"Exact private static seating HLSL")
    cx=new[custom.get_name()]["inputs"];req([x[0] for x in cx]==["BladeUV","Enable"],"Exact source private shader inputs")
    nodes={n.get_name():n for n in lib.get_material_expressions(master)}
    uv=nodes[cx[0][1]];enable=nodes[cx[1][1]]
    req(isinstance(uv,u.MaterialExpressionTextureCoordinate) and uv.get_editor_property("coordinate_index")==1,"Actual private UV1")
    req(isinstance(enable,u.MaterialExpressionPerInstanceCustomData) and enable.get_editor_property("data_index")==48,"Actual slot48 shader enable")
    req(mi.get_editor_property("parent")==master and effective(mi)==effective(orig_mi),"Exact original effective material instance palette/wind parameters")
    req(master.get_editor_property("max_world_position_offset_displacement")==original.get_editor_property("max_world_position_offset_displacement"),"Original WPO displacement cap unchanged")
    return {"source_nodes":len(old),"derivative_nodes":len(new),"all_original_wires_equal":True,"non_wpo_roots_equal":True,"original_wpo_preserved":True,"exact_shader_uv1":True,"exact_instance_data_enable48":True,"effective_parameters_equal":True,"effective_parameters_sha256":digest(effective(mi))}
def mesh_read(mesh,spec,mi):
    req(isinstance(mesh,u.StaticMesh) and mesh.get_material(0)==mi,"Actual derivative original source material clone")
    settings=editor.get_nanite_settings(mesh);req(settings.get_editor_property("enabled"),"Actual derivative Nanite enabled")
    req(not mesh.get_editor_property("allow_cpu_access"),"Original vendor CPU access unchanged")
    base=editor.get_lod_build_settings(mesh,0);req(prop(base,("use_full_precision_u_vs","use_full_precision_uvs")) and not prop(base,("generate_lightmap_u_vs","generate_lightmap_uvs")),"Exact full precision/no generated lightmap ordinal overwrite")
    rr,aa,oo=read_corners(mesh_copy(mesh),2);orig,attr,ord=source_rows(spec)
    req(len(rr)==len(orig)==spec["triangles"],"Exact source triangles")
    differences=mismatch(orig,attr,ord,rr,aa,oo)
    req(differences["all"]=={"missing_original_faces":0,"extra_derivative_faces":0},"Exact direct source attribute mismatch "+json.dumps(differences))
    req(Counter(oo)==Counter(ord),"All actual blade triangle counts unchanged")
    return {"source":spec["package"],"derivative":mesh.get_path_name(),"triangles":len(rr),"roots":len(set(oo)),"actual_nanite":True,"full_precision_uv":True,"all_original_complete_corner_attributes_equal":True,"actual_blade_ordinals_equal":True}
originals()
orig_mi=u.load_asset(part["sources"][0]["material"]);original=u.load_asset(attrs["original_master"])
req(isinstance(orig_mi,u.MaterialInstanceConstant) and isinstance(original,u.Material),"Actual original materials")
if PHASE=="author":
    req(not AUTHOR.exists() and not FRESH.exists() and not DIAG.exists(),"Fresh direct author result")
    req(new_files()==sorted(x["path"] for x in plan["prior_material_files"]),"Only exact prior two material derivatives staged")
    for row in plan["prior_material_files"]:req(sha(STAGE/row["path"])==row["sha256"],"Exact prior material byte identity")
    master=u.load_asset(MASTER);mi=u.load_asset(INSTANCE)
    req(isinstance(master,u.Material) and isinstance(mi,u.MaterialInstanceConstant),"Actual prior private material duplicates")
    g=material_read(master,mi,original,orig_mi)
    try:diag=reexport_diagnostic(part["sources"][0],mi)
    except Exception as ex:diag={"source":part["sources"][0]["package"],"diagnostic_failed":repr(ex),"scratch_saved":False}
    create(DIAG,{"status":"ACTUAL_PRIOR_REEXPORT_ATTRIBUTE_DIAGNOSTIC","evidence":diag,"native_derivative_accepted":False})
    meshes=[]
    for spec,target in zip(part["sources"],MESHES):
        mesh=EAL.duplicate_asset(spec["package"],target);req(isinstance(mesh,u.StaticMesh),"Private native mesh duplicate")
        direct=direct_ordinal(mesh,spec);mesh.set_material(0,mi)
        for name in ("positive_bounds_extension","negative_bounds_extension"):
            v=mesh.get_editor_property(name);mesh.set_editor_property(name,u.Vector(v.x,v.y,v.z+6.))
        result=mesh_read(mesh,spec,mi);result["direct_mesh_description"]=direct
        meshes.append(result);req(EAL.save_loaded_asset(mesh,False),"Save exact direct source derivative only")
    originals();req(new_files()==expected_new(),"Only four private derivative packages")
    create(AUTHOR,{"status":"PRIVATE_CLOVIREN_BLADE_DIRECT_AUTHORED_PENDING_FRESH","material":g,"meshes":meshes,"new_files":[{"path":x,"sha256":sha(STAGE/x)} for x in new_files()],"prior_reexport_diagnostic_sha256":sha(DIAG),"native_render_accepted":False,"release_eligible":False})
else:
    req(AUTHOR.is_file() and not FRESH.exists() and new_files()==expected_new(),"Exact authored derivative closure")
    a=read(AUTHOR);req(all(sha(STAGE/x["path"])==x["sha256"] for x in a["new_files"]),"Exact authored immutable bytes")
    master=u.load_asset(MASTER);mi=u.load_asset(INSTANCE);g=material_read(master,mi,original,orig_mi)
    meshes=[mesh_read(u.load_asset(target),spec,mi) for spec,target in zip(part["sources"],MESHES)]
    req(g==a["material"] and all(m=={k:v for k,v in old.items() if k!="direct_mesh_description"} for m,old in zip(meshes,a["meshes"])),"Fresh actual complete source and graph match")
    originals();req(all(sha(STAGE/x["path"])==x["sha256"] for x in a["new_files"]),"Fresh readback changed no package")
    create(FRESH,{"status":"FRESH_NATIVE_CLOVIREN_BLADE_SOURCE_VERIFIED_PENDING_GPU_ROOT_WIND","material":g,"meshes":meshes,"new_files":a["new_files"],"author_sha256":sha(AUTHOR),"native_render_accepted":False,"release_eligible":False})
u.log("STUDIO_CLOVIREN_BLADE_"+PHASE.upper()+" COMPLETE private only; GPU root and wind unverified")

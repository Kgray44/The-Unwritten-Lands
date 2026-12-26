"""Private native read-only Project Nature low-cost horizon qualification.
Reuses the exact already staged owned donor, exports original source textures
and actual original LOD geometry. Never saves packages or claims acceptance."""
import hashlib,json,os,math
from pathlib import Path
import unreal as u
R=Path(r"D:\UnwrittenLands");E=R/"Evidence";STAGE=R/"StudioVendorGrassRootGraph01"
PLAN=E/"studio-fab-grass-root-graph-01-plan.json";PLAN_SHA="aa78d12f97a1a73d4efccfb740f137b164b97eedb5c1b138cda5b56777c40588"
OLD=E/"studio-fab-grass-root-graph-01-raw.json";OLD_SHA="64710ba75fa8515364eb0b282b44f4c9a2a7279eb57b98db388429162d893327"
OUT=E/"PNFarGrassNativeSource01"
MESHES=("/Game/PN_FoliageCollection/Meshes/grassMesh/grass_12_01_mesh","/Game/PN_FoliageCollection/Meshes/grassMesh/lowGrass_01_01_SM")
OPACITY="/Game/PN_FoliageCollection/Textures/grassTextures/MasterTextures/springGrass_Opacity_8k"
PIVOTS=("/Game/PN_FoliageCollection/Textures/grassTextures/PivPainterTextures/grass_12_01_PIV","/Game/PN_FoliageCollection/Textures/grassTextures/PivPainterTextures/grass_12_01_VEC","/Game/PN_FoliageCollection/Textures/grassTextures/PivPainterTextures/lowGrass_01_02_PIV","/Game/PN_FoliageCollection/Textures/grassTextures/PivPainterTextures/lowGrass_VEC")
def req(x,m):
 if not x:raise RuntimeError(m)
def sha(p):
 with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def read(p):return json.loads(p.read_bytes())
def check():
 req(sha(PLAN)==PLAN_SHA and sha(OLD)==OLD_SHA,"exact actual previous source receipts")
 rows=read(PLAN)["files"];req(len(rows)==46,"exact previous owned donor closure")
 for row in rows:
  p=STAGE/row["path"];req(p.is_file() and p.stat().st_size==row["bytes"] and sha(p)==row["sha256"],"original donor changed "+row["path"])
 req({p.relative_to(STAGE).as_posix()for p in (STAGE/"Content").rglob("*")if p.is_file()}=={r["path"]for r in rows},"no unrelated staged package")
def atom(v):
 if isinstance(v,u.Object):return v.get_path_name()
 if isinstance(v,u.LinearColor):return [v.r,v.g,v.b,v.a]
 if isinstance(v,(str,int,float,bool))or v is None:return v
 return str(v)
def prop(o,k):
 try:return atom(o.get_editor_property(k))
 except Exception as exc:return {"unavailable":str(exc)}
def corners(mesh,lod,render,channels):
 dm=u.DynamicMesh();opt=u.GeometryScriptCopyMeshFromAssetOptions(apply_build_settings=False,request_tangents=False,use_build_scale=False);l=u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.RENDER_DATA if render else u.GeometryScriptLODType.SOURCE_MODEL,lod_index=lod)
 req(u.GeometryScriptOutcomePins.SUCCESS in u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(mesh,dm,opt,l,False),"actual geometry readback")
 q=u.GeometryScript_MeshQueries;n=(getattr(q,"get_num_triangle_i_ds",None)or getattr(q,"get_num_triangle_ids"))(dm);req(0<n<1000,"bounded actual authored low-cost geometry")
 def vals(row,cls,dim):
  v=[x for x in row if isinstance(x,cls)];req([x for x in row if isinstance(x,bool)]==[True] and len(v)==3,"actual native corner")
  return [tuple(getattr(x,k) for k in "xyz"[:dim])for x in v]
 tris=[]
 for i in range(n):
  pos=vals(q.get_triangle_positions(dm,i),u.Vector,3);norm=vals(q.get_triangle_normals(dm,i),u.Vector,3);uv=[vals(q.get_triangle_u_vs(dm,k,i),u.Vector2D,2)for k in range(channels)]
  tris.append([dict(p=pos[j],normal=norm[j],uv=[x[j] for x in uv])for j in range(3)])
 dm.reset();return dict(triangles=n,corners=tris)
def graph(lib,mat,root):
 req(root,"actual native graph output");Q=[root];nodes={}
 while Q:
  x=Q.pop();key=x.get_path_name()
  if key in nodes:continue
  req(len(nodes)<2000,"bounded native graph")
  names=list(lib.get_material_expression_input_names(x));inputs=list(lib.get_inputs_for_material_expression(mat,x));outputs=list(lib.get_input_node_output_names_for_material_expression(x))
  req(len(names)==len(inputs)==len(outputs),"actual graph pins")
  nodes[key]=dict(type=x.get_class().get_name(),edges=[dict(pin=str(n),source=v.get_path_name()if v else None,out=str(o))for n,v,o in zip(names,inputs,outputs)],properties={k:prop(x,k)for k in ("parameter_name","texture","sampler_type","material_function","const_a","const_b","r","g","b","a","default_value","collection")})
  Q.extend(v for v in inputs if v)
 return dict(root=root.get_path_name(),nodes=nodes)
def export(path,ext,exporter):
 t=u.load_asset(path);req(isinstance(t,u.Texture2D),"actual source texture")
 f=OUT/(path.rsplit("/",1)[1]+"."+ext);req(not f.exists(),"fresh export")
 task=u.AssetExportTask()
 for k,v in dict(object=t,filename=str(f),automated=True,replace_identical=False,prompt=False,exporter=exporter()).items():task.set_editor_property(k,v)
 req(u.Exporter.run_asset_export_task(task) and f.is_file() and f.stat().st_size>0,"actual source texture export")
 return dict(path=path,export=str(f),sha256=sha(f),bytes=f.stat().st_size,size=[t.blueprint_get_size_x(),t.blueprint_get_size_y()],srgb=prop(t,"srgb"),compression=prop(t,"compression_settings"),filter=prop(t,"filter"),mips=prop(t,"mip_gen_settings"),address_x=prop(t,"address_x"),address_y=prop(t,"address_y"),native_gpu_sample_verified=False)
def main():
 req(os.environ.get("STUDIO_PN_FAR_SOURCE_REVIEW")=="1" and Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()==STAGE and OUT.is_dir() and not (OUT/"NativeSource.json").exists(),"isolated read-only native source scope")
 check();lib=u.MaterialEditingLibrary;ed=u.get_editor_subsystem(u.StaticMeshEditorSubsystem);req(ed,"actual editor")
 old={r["package"]:r for r in read(OLD)["rows"]};rows=[];materials={};base=None
 for i,path in enumerate(MESHES):
  m=u.load_asset(path);req(isinstance(m,u.StaticMesh) and not ed.get_nanite_settings(m).get_editor_property("enabled") and not prop(m,"allow_cpu_access"),"original non-Nanite source/cpu flag")
  mat=m.get_material(0);req(mat.get_path_name()==old[path]["material"],"exact original material binding");master=mat
  while isinstance(master,u.MaterialInstance):master=master.get_editor_property("parent")
  req(isinstance(master,u.Material),"actual master");base=master
  src=corners(m,0,False,2);req(src["triangles"]==(68,356)[i] and json.loads(json.dumps(src["corners"]))==old[path]["actual_source"]["corners"],"exact previous actual native source corners")
  lods=[];req(ed.get_lod_count(m)==4,"actual original authored four LODs")
  for lod in range(4):
   geometry=corners(m,lod,True,2);req(geometry["triangles"]==((68,64,64,64),(356,178,89,64))[i][lod],"actual native LOD triangle roster")
   lods.append(dict(lod=lod,**geometry))
  rows.append(dict(package=path,source=src,actual_lods=lods,original_material=mat.get_path_name()))
  materials[path]=dict(master=master.get_path_name(),clip=master.get_editor_property("opacity_mask_clip_value"),masked=master.get_editor_property("blend_mode")==u.BlendMode.BLEND_MASKED,two_sided=master.get_editor_property("two_sided"))
  req(materials[path]["masked"] and materials[path]["two_sided"] and abs(materials[path]["clip"]-.3333)<1e-5,"original actual opacity/material")
 p=u.MaterialProperty;opacity=graph(lib,base,lib.get_material_property_input_node(base,p.MP_OPACITY_MASK))
 opacity["output"]=str(lib.get_material_property_input_node_output_name(base,p.MP_OPACITY_MASK))
 req(any(isinstance(v["properties"]["texture"],str) and v["properties"]["texture"].split(".")[0]==OPACITY for v in opacity["nodes"].values()),"authentic actual opacity source graph must identify original atlas; otherwise hold")
 wpo=graph(lib,base,lib.get_material_property_input_node(base,p.MP_WORLD_POSITION_OFFSET))
 req(any(v["properties"]["material_function"]=="/Game/PN_FoliageCollection/Materials/MaterialFunctions/PN_AnimationShader.PN_AnimationShader" for v in wpo["nodes"].values()),"original real PivotPainter animation function")
 # Export original source images, not synthetic render/opacity. Effective
 # sample channel/encoding and source pivot map coordinates remain offline gates.
 textures=[export(OPACITY,"png",u.TextureExporterPNG)]
 for path in PIVOTS:
  hdr=path.endswith("_PIV");textures.append(export(path,"exr" if hdr else "png",u.TextureExporterEXR if hdr else u.TextureExporterPNG))
 check()
 result=dict(status="ACTUAL_PN_LOW_COST_SOURCE_LOD_AND_TEXTURE_EXPORT_PENDING_ROOT_ALPHA_WIND",rows=rows,materials=materials,opacity_graph=opacity,wpo_graph=wpo,textures=textures,prior_source_sha256=OLD_SHA,original_packages_unchanged=True,root_decode_verified=False,alpha_projection_verified=False,actual_owner_wind=False,actual_render=False,release_eligible=False)
 with (OUT/"NativeSource.json").open("x",encoding="utf-8")as f:json.dump(result,f)
 u.log("STUDIO_PN_FAR_SOURCE COMPLETE meshes=2 original_lods=8 original_texture_exports=5 optical=0")
if __name__=="__main__":main()

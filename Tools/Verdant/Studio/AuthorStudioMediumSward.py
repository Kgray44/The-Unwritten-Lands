"""Private two rooted medium-cell native author/fresh. Never standalone owner runtime."""
from pathlib import Path
import hashlib,importlib.util,json,math,os,sys
R=Path(r'D:\UnwrittenLands');E=R/'Evidence';STAGE=R/'StudioMediumSwardNativeReview';PARENT=R/'StudioBermudaRootCPUNative-fe07326e'
HELP=E/'studio-bermuda-micropatch-native-script.py';HELP_SHA='85ee7cfbe81f4ddde66caa7e7a44cecd6b62f9477d0626ed323c371316cc87b7';FRESH=PARENT/'Saved/RootCPUFresh.json';FRESH_SHA='25f1147aed7881f1315a21ca83866a67fa2bd9b78737af83e8382e40fb72a5b9';NATIVE='/Game/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward';MAT=NATIVE+'/M_BermudaMediumSwardRootWind';DEN=4096

def req(ok,msg):
 if not ok:raise RuntimeError(msg)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def read(p):return json.loads(p.read_bytes())
def exact(p,h):req(p.resolve()==p and p.is_file() and sha(p)==h,'exact source bytes changed: '+str(p))
def bind(plan,pin):
 exact(HELP,HELP_SHA);exact(FRESH,FRESH_SHA);exact(plan,pin);loader=importlib.util.spec_from_file_location('MediumPrior',HELP);native=importlib.util.module_from_spec(loader);loader.loader.exec_module(native)
 cpu,w,m,old,r,f,ref,b,attrs,prior,oldparts=native.bind();doc=read(plan)
 req(doc['status']=='EXACT_MEDIUM_SWARD_SOURCE_PLAN_NATIVE_NOT_RUN' and doc['root_denominator']==DEN and doc['source_scale']==1. and len(doc['parts'])==2 and not doc['actual_native_render'] and not doc['release_eligible'],'exact bounded root-seated medium source plan')
 specs=[]
 for i,row in enumerate(doc['parts']):
  sp=Path(row['spec_path']);obj=Path(row['obj_path']);req(sp.parent==obj.parent==plan.parent,'private source plan paths');exact(sp,row['spec_sha256']);exact(obj,row['obj_sha256']);s=read(sp);n=s['stats']['roots'];t=s['stats']['triangles'];req(s['name']==f'SM_BermudaMediumSwardRootUV_CPU_{i:02d}' and s['package']==NATIVE+'/'+s['name'] and s['root_denominator']==DEN and 0<n<DEN and 0<t<=30000 and len(s['reference'])==len(s['attrs'])==t and len(s['roots'])==n and s['stats']['root_pair_conflicts']==0 and s['stats']['root_pair_separation_m']==.008,'exact intended medium mesh')
  s['part']={'source_triangles':t,'source_vertices':s['source_vertices']};s['obj_path']=str(obj);s['root_rows']=s['roots'];s['roots']={x['ordinal']:x for x in s['root_rows']};req(set(s['roots'])==set(range(n)),'source stable ordinal roster');specs.append(s)
 return native,cpu,w,m,old,r,f,ref,b,attrs,prior,specs

def code(w):
 original=w.CODE.read_text().replace('\r','');req(original.count('762.0')==3,'exact original shader ordinal bound');return original.replace('762.0','4096.0')

def graph(u,lib,w,mat,base,mpc):
 req(mat.get_path_name()==MAT+'.'+MAT.rsplit('/',1)[1] and w.surface(u,lib,mat)==base,'all original surface pins preserved')
 node=lib.get_material_property_input_node(mat,u.MaterialProperty.MP_WORLD_POSITION_OFFSET);req(isinstance(node,u.MaterialExpressionCustom) and node.get_editor_property('code').replace('\r','')==code(w) and node.get_editor_property('output_type')==u.CustomMaterialOutputType.CMOT_FLOAT3,'only exact root ordinal bound differentiated')
 pins=w.incoming(lib,mat,node);req(list(pins)==['RootUV1','RootUV2','Clock','WindVelocity'],'same source root wind pins');uv1,uv2,clock,wind=[v[0] for v in pins.values()]
 req(all(isinstance(q,u.MaterialExpressionTextureCoordinate) and q.get_editor_property('coordinate_index')==i and q.get_editor_property('u_tiling')==1. and q.get_editor_property('v_tiling')==1. for q,i in ((uv1,1),(uv2,2))) and isinstance(clock,u.MaterialExpressionTime) and isinstance(wind,u.MaterialExpressionCollectionParameter) and wind.get_editor_property('collection')==mpc and str(wind.get_editor_property('parameter_name'))=='WindVelocity' and abs(mat.get_editor_property('max_world_position_offset_displacement')-w.MAX_OFFSET_CM)<1.e-5,'exact actual living wind and zero-heel shader contract')
 return dict(surface=base,material=mat.get_path_name(),wpo_sha256=hashlib.sha256(code(w).encode()).hexdigest(),root_denominator=DEN,actual_optical_motion='NOT_RUN')

def set_uv(u,m,dm,rows):
 api=u.GeometryScript_UVs;setnum=getattr(api,'set_num_u_v_sets',None) or getattr(api,'set_num_uv_sets',None) or getattr(api,'set_num_u_vs_ets',None);settri=getattr(api,'set_mesh_triangle_u_vs',None) or getattr(api,'set_mesh_triangle_uvs',None);req(callable(setnum) and callable(settri),'native explicit UV APIs');setnum(dm,3)
 for i,r in enumerate(rows):
  for ch in (1,2):
   tri=u.GeometryScriptUVTriangle();values=[u.Vector2D(*a[ch-1]) for a in r];req(all(m.set_prop(tri,(f'UV{j}',f'uv{j}',f'u_v{j}'),v) for j,v in enumerate(values)),'native root UV fields')
   out=settri(dm,ch,i,tri,i!=len(rows)-1 or ch!=2);req(isinstance(out,tuple) and [x for x in out if isinstance(x,bool)]==[True],'actual root UV write')

def verify(u,editor,m,old,native,mesh,mat,spec):
 n=spec['stats']['triangles'];req(isinstance(mesh,u.StaticMesh) and mesh.get_path_name()==spec['package']+'.'+spec['name'] and mesh.get_num_triangles(0)==n,'exact native mesh path/LOD0')
 req(editor.get_lod_count(mesh)==1 and editor.get_num_uv_channels(mesh,0)==3 and not editor.get_nanite_settings(mesh).get_editor_property('enabled') and editor.get_simple_collision_count(mesh)==0 and editor.get_convex_collision_count(mesh)==0 and editor.get_collision_complexity(mesh)!=u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE,'actual native single LOD rooted nonblocking setup')
 build=editor.get_lod_build_settings(mesh,0);scale=build.get_editor_property('BuildScale3D');req(all(abs(a-1.)<1.e-6 for a in (scale.x,scale.y,scale.z)) and not build.get_editor_property('recompute_normals') and m.read_prop(build,('bUseFullPrecisionUVs','use_full_precision_u_vs','use_full_precision_uvs')) is True and m.read_prop(build,('bGenerateLightmapUVs','generate_lightmap_u_vs','generate_lightmap_uvs')) is False and m.read_prop(mesh,('bAllowCPUAccess','allow_cpu_access','allow_c_p_u_access')) is True,'native full precision, same scale and actual CPU flag')
 req(len(mesh.get_editor_property('static_materials'))==1 and mesh.get_num_sections(0)==1 and mesh.get_material(0)==mat and editor.get_lod_material_slot(mesh,0,0)==0,'exact original derivative material')
 bounds=mesh.get_bounds();c=bounds.origin;e=bounds.box_extent;lo=[c.x-e.x,c.y-e.y,c.z-e.z];hi=[c.x+e.x,c.y+e.y,c.z+e.z];req(max(abs(x-y) for x,y in zip(lo+hi,spec['bounds_min_cm']+spec['bounds_max_cm']))<=.00002,'native exact physical bounds')
 dm,actual,uv=native.copy_source(u,mesh,n);rows,proof=native.match_subset(old,spec,actual);roots=set();bottoms={};maxerr=0.
 for i,row in enumerate(rows):
  for j,((xy,ho,rid),a,b) in enumerate(zip(row,uv(i,1),uv(i,2))):
   err=max(math.dist(xy,a),math.dist(ho,b));req(err<=2.e-7 and abs(b[1]-(rid+.5)/DEN)<=2.e-7,'all actual root coordinates/ordinal UVs');maxerr=max(maxerr,err);roots.add(rid)
   if ho[0]==0.:
    req(b[0]==0. and abs(actual[i][j][0][2])<=.00002,'real zero-height heel');p=tuple(q*.01 for q in actual[i][j][0][:2]);bottoms.setdefault(rid,set()).add(tuple(round(q,7) for q in p))
 req(roots==set(spec['roots'])==set(bottoms),'all actual zero-height source roots')
 for rid,points in bottoms.items():
  expected=spec['roots'][rid]['actual_bottom_m'];req(len(points)==len(expected) and all(any(math.dist(p,q)<=2.e-7 for q in expected) for p in points),'all actual bottom coordinates')
 radius=max(math.hypot(c[0][0],c[0][1])*.01 for t in actual for c in t)
 req(abs(radius-spec['native_static_radius_m'])<=2.e-7 and spec['native_clearance_radius_m']==spec['native_static_radius_m']+.003,'actual native clearance envelope')
 dm.reset();return dict(package=mesh.get_path_name(),geometry=proof,native_static_radius_m=radius,clearance_radius_m=spec['native_clearance_radius_m'],actual_bounds_min_cm=lo,actual_bounds_max_cm=hi,root_count=len(roots),zero_height_roots=len(bottoms),root_denominator=DEN,max_root_uv_error=maxerr,allow_cpu_access=True,actual_runtime_cpu_render_buffer='NOT_RUN',actual_rendered_motion='NOT_RUN')

def import_source(u,editor,m,native,old,spec,mat):
 req(not u.EditorAssetLibrary.does_asset_exist(spec['package']),'fresh native mesh only');ui=u.FbxImportUI()
 for k,v in {'automated_import_should_detect_type':False,'mesh_type_to_import':u.FBXImportType.FBXIT_STATIC_MESH,'import_mesh':True,'import_as_skeletal':False,'import_materials':False,'import_textures':False}.items():ui.set_editor_property(k,v)
 cfg=ui.get_editor_property('static_mesh_import_data')
 for k,v in {'combine_meshes':False,'auto_generate_collision':False,'build_nanite':False,'normal_import_method':u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,'remove_degenerates':False,'convert_scene':False,'force_front_x_axis':False,'convert_scene_unit':False,'import_uniform_scale':100.,'transform_vertex_to_absolute':True}.items():cfg.set_editor_property(k,v)
 req(m.set_prop(cfg,('bGenerateLightmapUVs','generate_lightmap_u_vs','generate_lightmap_uvs'),False),'disable generated lightmap UV')
 t=u.AssetImportTask()
 for k,v in {'filename':spec['obj_path'],'destination_path':NATIVE,'destination_name':spec['name'],'automated':True,'replace_existing':False,'save':False,'options':ui}.items():t.set_editor_property(k,v)
 u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]);paths=list(t.get_editor_property('imported_object_paths'));req(len(paths)==1,'one native mesh import');mesh=u.load_asset(paths[0]);req(isinstance(mesh,u.StaticMesh) and mesh.get_path_name()==spec['package']+'.'+spec['name'],'exact native mesh identity')
 dm,actual,uv=native.copy_source(u,mesh,spec['stats']['triangles']);rows,_=native.match_subset(old,spec,actual);set_uv(u,m,dm,rows)
 opts=u.GeometryScriptCopyMeshToAssetOptions(enable_recompute_normals=False,enable_recompute_tangents=False,enable_remove_degenerates=False,use_original_vertex_order=True,use_build_scale=False,replace_materials=False,emit_transaction=False);req(m.set_prop(opts,('GenerateLightmapUVs','generate_lightmap_u_vs','generate_lightmap_uvs'),(getattr(u.GeometryScriptGenerateLightmapUVOptions,'DO_NOT_GENERATE_LIGHTMAP_U_VS',None) or getattr(u.GeometryScriptGenerateLightmapUVOptions,'DO_NOT_GENERATE_LIGHTMAP_UVS'))),'exact no generated UV write');ret=u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm,mesh,opts,u.GeometryScriptMeshWriteLOD(lod_index=0),False);req(u.GeometryScriptOutcomePins.SUCCESS in ret,'actual native rooted geometry write');dm.reset()
 build=editor.get_lod_build_settings(mesh,0);req(m.set_prop(build,('bUseFullPrecisionUVs','use_full_precision_u_vs','use_full_precision_uvs'),True) and m.set_prop(build,('bGenerateLightmapUVs','generate_lightmap_u_vs','generate_lightmap_uvs'),False),'native full precision UV retention');editor.set_lod_build_settings(mesh,0,build)
 setcpu=getattr(editor,'set_allow_cpu_access',None) or getattr(editor,'set_allow_c_p_u_access',None);req(callable(setcpu),'native CPU setter');setcpu(mesh,True);req(len(mesh.get_editor_property('static_materials'))==1,'one native source section');mesh.set_material(0,mat);return mesh

def main():
 import unreal as u
 root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve();req(root==STAGE and root==Path(os.environ['UNWRITTEN_MEDIUM_PROJECT']),'exact private native stage');mode=os.environ['UNWRITTEN_MEDIUM_MODE'];req(mode in ('author','fresh'),'actual native phase');guard=lambda:not (R/'gaming-mode.gate').exists() and not Path(os.environ['UNWRITTEN_MEDIUM_YIELD']).exists();req(guard(),'owner yield');plan=Path(os.environ['UNWRITTEN_MEDIUM_PLAN']);pin=os.environ['UNWRITTEN_MEDIUM_PLAN_SHA'];native,cpu,w,m,old,r,f,ref,b,attrs,prior,specs=bind(plan,pin)
 for row in prior['files']:exact(root/row['package'],row['sha256'])
 editor=u.get_editor_subsystem(u.StaticMeshEditorSubsystem);req(editor is not None,'native full editor');lib=u.MaterialEditingLibrary;base=u.load_asset(old.MATERIAL);wind=u.load_asset(w.DERIV);mpc=u.load_asset(w.MPC);surface=w.surface(u,lib,base);req(w.verify_graph(u,lib,wind,surface,mpc)==f['graph'],'actual original unchanged root-wind graph');source=u.load_asset(prior['proof']['source_mesh']['native_package']);req(cpu.new_geometry(u,editor,source,m,old,r,ref,b,attrs,wind)==prior['proof'],'actual original native source unchanged');author=root/'Saved/MediumSwardAuthor.json';fresh=root/'Saved/MediumSwardFresh.json';req(not fresh.exists(),'fresh new evidence only')
 if mode=='author':
  req(not author.exists() and w.seal(old,root)==prior['files'] and not u.EditorAssetLibrary.does_asset_exist(MAT),'original exact assets only');req(u.EditorAssetLibrary.make_directory(NATIVE),'new private derivative package directory');mat=u.EditorAssetLibrary.duplicate_asset(w.DERIV,MAT);req(isinstance(mat,u.Material),'new material only');node=lib.get_material_property_input_node(mat,u.MaterialProperty.MP_WORLD_POSITION_OFFSET);node.set_editor_property('code',code(w));g=graph(u,lib,w,mat,surface,mpc);req(not list(lib.recompile_material(mat)) and guard() and u.EditorAssetLibrary.save_loaded_asset(mat,False),'native compile/save new ordinal derivative only');proof=[]
  for spec in specs:
   req(guard(),'owner yield');mesh=import_source(u,editor,m,native,old,spec,mat);q=verify(u,editor,m,old,native,mesh,mat,spec);req(guard() and u.EditorAssetLibrary.save_loaded_asset(mesh,False),'save new medium native mesh only');proof.append(q);u.log('STUDIO_MEDIUM_SWARD_PART '+json.dumps(q))
  files=w.seal(old,root);req(len(files)==len(prior['files'])+3 and all(row in files for row in prior['files']),'two meshes + one derivative only');author.write_text(json.dumps(dict(status='NATIVE_MEDIUM_SWARD_AUTHORED_PENDING_FRESH',plan_sha256=pin,graph=g,proof=proof,files=files,actual_native_render=False,release_eligible=False),indent=2));u.log('STUDIO_MEDIUM_SWARD_AUTHOR COMPLETE parts=2')
 else:
  a=read(author);req(a['status']=='NATIVE_MEDIUM_SWARD_AUTHORED_PENDING_FRESH' and a['plan_sha256']==pin and a['files']==w.seal(old,root),'exact prior native author');mat=u.load_asset(MAT);g=graph(u,lib,w,mat,surface,mpc);proof=[]
  for spec in specs:
   req(guard(),'owner yield');q=verify(u,editor,m,old,native,u.load_asset(spec['package']),mat,spec);proof.append(q);u.log('STUDIO_MEDIUM_SWARD_PART '+json.dumps(q))
  req(g==a['graph'] and proof==a['proof'] and a['files']==w.seal(old,root) and guard(),'independent native fresh proof unchanged');fresh.write_text(json.dumps({**a,'status':'FRESH_NATIVE_MEDIUM_SWARD_SOURCE_VERIFIED_PENDING_TERRAIN_RENDER_MOTION','author_sha256':sha(author),'runtime_qualified':False,'actual_runtime_cpu_render_buffer':'NOT_RUN','actual_optical_motion':'NOT_RUN'},indent=2));u.log('STUDIO_MEDIUM_SWARD_FRESH VERIFIED parts=2')
if __name__=='__main__':main()

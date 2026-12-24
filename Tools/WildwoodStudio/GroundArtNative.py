"""One private native author OR genuinely fresh read-only graph/mesh verification."""
import json,math,os,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from GroundArtSource import *
from GroundArtNativeGraph import build,verify
from VerifyPrivateCC0 import INTERCHANGE_DESCRIPTOR_SHA,INTERCHANGE_PIPELINE_SHA,INTERCHANGE_PIPELINE
def bounds(mesh):
    b=mesh.get_bounds();e=b.box_extent;o=b.origin
    return {"dimensions_cm":[2*e.x,2*e.y,2*e.z],"center_cm":[o.x,o.y,o.z],"min_z_cm":o.z-e.z}
def mesh_check(u,editor,a,spec,material):
    assert isinstance(a,u.StaticMesh)
    assert editor.get_simple_collision_count(a)==editor.get_convex_collision_count(a)==0
    assert editor.get_collision_complexity(a)!=u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
    assert not editor.get_nanite_settings(a).get_editor_property("enabled")
    assert editor.get_lod_count(a)>=1 and editor.get_num_uv_channels(a,0)>=1
    assert a.get_num_triangles(0)==spec["triangles"]
    b=bounds(a);d=b["dimensions_cm"];e=spec["native_bounds_expected_cm"]
    assert all(math.isfinite(x) and x>0 for x in d)
    assert all(abs(x-y)<=max(.15,.05*y) for x,y in zip(sorted(d[:2])+d[2:],sorted(e[:2])+e[2:])),(a.get_path_name(),d,e)
    slots=a.get_editor_property("static_materials");assert len(slots)>0 and all(a.get_material(i)==material for i in range(len(slots)))
    # Actual UE5.9 Blueprint-exposed render section mapping, not only slot
    # array size. Read each section of highest-detail LOD from the full editor.
    sections=a.get_num_sections(0);assert sections>0
    section_rows=[]
    for i in range(sections):
        slot=editor.get_lod_material_slot(a,0,i)
        assert 0<=slot<len(slots) and a.get_material(slot)==material,(a.get_path_name(),i,slot)
        section_rows.append({"section":i,"material_slot":slot,
                             "casts_shadow":bool(editor.is_section_cast_shadow_enabled(a,0,i)),
                             "collision_section_flag":bool(editor.is_section_collision_enabled(a,0,i))})
    u.log("STUDIO_GROUND_ART_MESH_READ "+json.dumps({"mesh":a.get_path_name(),"triangles":a.get_num_triangles(0),"dimensions_cm":d,"sections":section_rows}))
    return {**b,"source":spec,"native_package":a.get_path_name(),"material":material.get_path_name(),"triangles":a.get_num_triangles(0),"material_slots":len(slots),"lod0_sections":section_rows}
def seal(root,sink):
    out=[]
    for path in sorted(p for p in sink.rglob("*") if p.is_file()):
        assert path.resolve()==path and path.suffix in (".uasset",".uexp",".ubulk",".uptnl"),path
        out.append({"package":path.relative_to(root).as_posix(),"bytes":path.stat().st_size,"sha256":sha(path)})
    return out
def deps(u,root,files):
    reg=u.AssetRegistryHelpers.get_asset_registry();reg.scan_paths_synchronous([NATIVE_ROOT,MPC.rsplit("/",1)[0],INTERCHANGE_PIPELINE.rsplit("/",1)[0]],True)
    options=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True,include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
    packages={"/Game/"+Path(f["package"]).relative_to("Content").with_suffix("").as_posix() for f in files if f["package"].endswith(".uasset")}|{MPC}
    edges={}
    for pack in sorted(packages):
        assert u.EditorAssetLibrary.does_asset_exist(pack)
        found=sorted(str(x) for x in reg.get_dependencies(u.Name(pack),options) or [])
        for dep in found:
            if dep.startswith("/Game/"):assert dep in packages,(pack,dep)
            elif dep.startswith("/Script/"):pass
            elif dep.startswith("/Engine/"):assert u.EditorAssetLibrary.does_asset_exist(dep) or u.load_asset(dep)
            elif dep==INTERCHANGE_PIPELINE:
                plugin=Path(u.Paths.convert_relative_path_to_full(u.Paths.engine_dir())).resolve()/"Plugins/Interchange/Runtime"
                assert sha(plugin/"Content/Pipelines/DefaultTexturePipeline.uasset")==INTERCHANGE_PIPELINE_SHA and sha(plugin/"Interchange.uplugin")==INTERCHANGE_DESCRIPTOR_SHA
                assert u.load_asset(dep)
                assert all(str(x).startswith("/Script/") for x in reg.get_dependencies(u.Name(dep),options) or [])
            else:raise ValueError((pack,dep))
        edges[pack]=found
    return edges
def main():
    import unreal as u
    work=Path(r"D:\UnwrittenLands");root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    assert root==Path(os.environ["UNWRITTEN_GROUND_ART_PROJECT"]).resolve() and root.parent==work and root.name.startswith("StudioGroundArtNativeAuthor-")
    source=work/"StudioGroundArtCC0-20261224";assert os.environ["UNWRITTEN_GROUND_ART_PIN"]==MANIFEST
    mode=os.environ["UNWRITTEN_GROUND_ART_MODE"];assert mode in ("author","fresh")
    yield_path=Path(os.environ["UNWRITTEN_GROUND_ART_YIELD"]);boundary=lambda:not (work/"gaming-mode.gate").exists() and not yield_path.exists()
    assert boundary();rows=validate(source)
    mpc_file=root/"Content/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.uasset";assert sha(mpc_file)==MPC_SHA
    mpc=u.load_asset(MPC);assert isinstance(mpc,u.MaterialParameterCollection) and "WindVelocity" in [str(x) for x in mpc.get_vector_parameter_names()]
    editor=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    assert editor is not None,"Full private offscreen -ExecutePythonScript editor is required; commandlet subsystem is absent"
    # Preflight methods against the actual reflected API before any import.
    for method in ("get_simple_collision_count","get_convex_collision_count","get_collision_complexity","get_nanite_settings",
                   "get_lod_count","get_num_uv_channels","get_lod_material_slot","is_section_cast_shadow_enabled","is_section_collision_enabled"):
        assert callable(getattr(editor,method,None)),("Missing actual StaticMeshEditorSubsystem API",method)
    assert callable(getattr(u.StaticMesh,"get_num_sections",None))
    u.log("STUDIO_GROUND_ART_FULL_EDITOR_SUBSYSTEM_ADMITTED "+mode)
    lib=u.MaterialEditingLibrary;tools=u.AssetToolsHelpers.get_asset_tools();ea=u.EditorAssetLibrary
    sink=root/"Content/Foundry/StudioGroundArtCC0";author=root/"Saved/GroundArtAuthor.json";fresh=root/"Saved/GroundArtFresh.json"
    assert not fresh.exists()
    def task(file,folder,name=None,options=None):
        t=u.AssetImportTask()
        for k,v in {"filename":str(file),"destination_path":folder,"automated":True,"replace_existing":False,"save":False}.items():t.set_editor_property(k,v)
        if name:t.set_editor_property("destination_name",name)
        if options:t.set_editor_property("options",options)
        tools.import_asset_tasks([t]);return [u.load_asset(x) for x in t.get_editor_property("imported_object_paths")]
    if mode=="author":
        assert not sink.exists() and not author.exists()
        native=[]
        for row in rows:
            assert boundary()
            aid=row["id"];folder=NATIVE_ROOT+"/"+aid;assets={};c=u.TextureCompressionSettings
            for name in TEXTURES:
                result=task(texture_path(source,aid,name),folder+"/Textures",name)
                assert len(result)==1 and isinstance(result[0],u.Texture2D)
                tex=result[0];assert tex.get_path_name()==folder+"/Textures/"+name+"."+name
                tex.set_editor_property("srgb",name=="T_Diffuse");tex.set_editor_property("compression_settings",c.TC_NORMALMAP if name=="T_Normal" else c.TC_MASKS if name=="T_ARM" else c.TC_DEFAULT)
                if name=="T_Normal":tex.set_editor_property("flip_green_channel",True)
                assert ea.save_loaded_asset(tex,False);assets[name]=tex
            mat=build(u,lib,tools,assets,source,aid,mpc,row["living"],row["stem"])
            ui=u.FbxImportUI()
            for k,v in {"automated_import_should_detect_type":False,"mesh_type_to_import":u.FBXImportType.FBXIT_STATIC_MESH,"import_mesh":True,"import_as_skeletal":False,"import_materials":False,"import_textures":False}.items():ui.set_editor_property(k,v)
            cfg=ui.get_editor_property("static_mesh_import_data")
            for k,v in {"combine_meshes":False,"auto_generate_collision":False,"build_nanite":False,"normal_import_method":u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,"remove_degenerates":False,"convert_scene":True,"convert_scene_unit":True,"import_uniform_scale":1.,"transform_vertex_to_absolute":True}.items():cfg.set_editor_property(k,v)
            meshes=task(source/aid/(aid+"_2k.fbx"),folder+"/StaticMeshes",options=ui)
            assert len(meshes)==len(row["meshes"]) and all(isinstance(x,u.StaticMesh) for x in meshes)
            seen=set()
            for spec in row["meshes"]:
                assert boundary()
                matches=[x for x in meshes if x.get_name().casefold().endswith(spec["node"].casefold())]
                assert len(matches)==1,(spec["node"],[x.get_path_name() for x in meshes]);a=matches[0];assert a.get_path_name() not in seen
                seen.add(a.get_path_name())
                for i in range(len(a.get_editor_property("static_materials"))):a.set_material(i,mat)
                read=mesh_check(u,editor,a,spec,mat);assert ea.save_loaded_asset(a,False)
                native.append({"id":aid,**read})
        assert len(native)==13 and boundary() and sha(mpc_file)==MPC_SHA
        files=seal(root,sink);assert len([x for x in files if x["package"].endswith(".uasset")])==25 # 13 meshes + 3 materials + 9 textures
        with author.open("x",encoding="utf8") as f:json.dump({"status":"AUTHORED_NATIVE_PENDING_FRESH","source_manifest_sha256":MANIFEST,"source_fbx_sha256":FBX,"publication_authority":False,"rows":native,"files":files},f,indent=2)
        u.log("STUDIO_GROUND_ART_AUTHOR COMPLETE meshes=13 materials=3 textures=9")
    else:
        a=load(author);assert a["status"]=="AUTHORED_NATIVE_PENDING_FRESH" and a["source_manifest_sha256"]==MANIFEST and a["source_fbx_sha256"]==FBX and a["files"]==seal(root,sink)
        prior={(q["id"],q["source"]["node"]):q for q in a["rows"]};assert len(prior)==13
        verified=[];read={}
        for row in rows:
            assert boundary()
            aid=row["id"];mat=u.load_asset(NATIVE_ROOT+"/"+aid+"/Materials/M_"+aid)
            read[aid]=verify(u,lib,source,aid,mpc,mat,row["living"],row["stem"])
            for spec in row["meshes"]:
                q=prior.pop((aid,spec["node"]));mesh=u.load_asset(q["native_package"])
                actual=mesh_check(u,editor,mesh,spec,mat)
                for key in ("dimensions_cm","center_cm"):
                    assert all(abs(x-y)<.01 for x,y in zip(actual[key],q[key]))
                assert actual["source"]==q["source"] and actual["triangles"]==q["triangles"] and actual["native_package"]==q["native_package"]
                assert actual["lod0_sections"]==q["lod0_sections"] and actual["material_slots"]==q["material_slots"]
                verified.append({"id":aid,**actual})
        assert not prior and len(verified)==13 and sum(len(v["textures"]) for v in read.values())==9
        edges=deps(u,root,a["files"])
        assert a["files"]==seal(root,sink) and sha(mpc_file)==MPC_SHA and boundary()
        with fresh.open("x",encoding="utf8") as f:json.dump({"status":"FRESH_NATIVE_ASSET_GRAPH_VERIFIED_PENDING_RENDER","source_manifest_sha256":MANIFEST,"source_fbx_sha256":FBX,"author_sha256":sha(author),"rows":verified,"materials":read,"files":a["files"],"dependency_edges":edges,"MPC_sha256":MPC_SHA,"runtime_visual_motion_contact":"NOT_RUN","publication_authority":False,"release_eligible":False},f,indent=2)
        u.log("STUDIO_GROUND_ART_FRESH VERIFIED meshes=13 materials=3 textures=9")
if __name__=="__main__":main()

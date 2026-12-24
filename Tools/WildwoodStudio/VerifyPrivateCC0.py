"""Fresh native reopen proof, read-only. Never admits runtime art by itself."""
from pathlib import Path
import math,os,sys,json
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CC0Source import validate,sha,EXPECTED_MANIFEST,NATIVE_ROOT,IDS
from FBXSourceTransform import native_specs
from TextureSourceHeader import provider_texture,registry_dimensions
MPC="/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind"
MPC_SHA="743ead334fb1d0061f27ceca8042bd0a0b976e28cb9fa227a28fb3f82ff92555"
INTERCHANGE_PIPELINE="/Interchange/Pipelines/DefaultTexturePipeline"
INTERCHANGE_PIPELINE_SHA="cec3eb347076a6e96d1b949ad2e3dbee7d8de4ed2b902d0bb84c112e9c2d63ed"
INTERCHANGE_DESCRIPTOR_SHA="b3856516db690884f8025f3cfd116fd4dd6357b605dbd86fe138d0ed015c3115"
def verify_material_graph(u,lib,mpc,w,mat,expected_folder,living):
    source_root=Path(os.environ["UNWRITTEN_STUDIO_CC0_SOURCE"])
    asset_id=expected_folder.rsplit("/",1)[-1]
    assert asset_id in IDS
    # Explicit fresh registry scan reads persisted native package tags.
    # UE Texture2D's Dimensions tag is derived directly from GetImportedSize,
    # which returns FTextureSource::GetLogicalSize for uncooked editor assets.
    registry=u.AssetRegistryHelpers.get_asset_registry()
    registry.scan_paths_synchronous([expected_folder+"/Textures"],True)
    assert isinstance(mat,u.Material)
    assert mat.get_path_name().startswith(expected_folder+"/Materials/")
    assert mat.get_editor_property("two_sided")==living
    assert mat.get_editor_property("blend_mode")== (u.BlendMode.BLEND_MASKED if living else u.BlendMode.BLEND_OPAQUE)
    assert mat.get_editor_property("shading_model")== (u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE if living else u.MaterialShadingModel.MSM_DEFAULT_LIT)
    assert lib.has_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    p=u.MaterialProperty;checked={}
    sampler=u.MaterialSamplerType;compression=u.TextureCompressionSettings
    props=[(p.MP_BASE_COLOR,"RGB","T_Diffuse",True,compression.TC_DEFAULT,sampler.SAMPLERTYPE_COLOR),
           (p.MP_NORMAL,"RGB","T_Normal",False,compression.TC_NORMALMAP,sampler.SAMPLERTYPE_NORMAL),
           (p.MP_AMBIENT_OCCLUSION,"R","T_ARM",False,compression.TC_MASKS,sampler.SAMPLERTYPE_MASKS),
           (p.MP_ROUGHNESS,"G","T_ARM",False,compression.TC_MASKS,sampler.SAMPLERTYPE_MASKS),
           (p.MP_METALLIC,"B","T_ARM",False,compression.TC_MASKS,sampler.SAMPLERTYPE_MASKS)]
    if living:props.append((p.MP_OPACITY_MASK,"R","T_Alpha",False,compression.TC_MASKS,sampler.SAMPLERTYPE_MASKS))
    for k,output,name,srgb,compress,sample in props:
        n=lib.get_material_property_input_node(mat,k);assert isinstance(n,u.MaterialExpressionTextureSample)
        assert str(lib.get_material_property_input_node_output_name(mat,k)).upper()==output,(k,name)
        tex=n.get_editor_property("texture");assert isinstance(tex,u.Texture2D) and tex.get_name()==name
        assert tex.get_path_name().startswith(expected_folder+"/Textures/")
        # Blueprint platform size may be the default texture while UE async
        # compilation is pending. Source resolution is an independent native
        # asset-registry field, not a currently resident mip or placeholder.
        platform_before=[tex.blueprint_get_size_x(),tex.blueprint_get_size_y()]
        source_file,source_dimensions=provider_texture(source_root,asset_id,name)
        import_data=tex.get_editor_property("asset_import_data")
        assert import_data is not None
        actual_filename=Path(import_data.get_first_filename()).resolve()
        assert actual_filename==source_file,("native texture source file mismatch",tex.get_path_name(),str(actual_filename),str(source_file))
        tags=u.EditorAssetLibrary.get_tag_values(tex.get_path_name())
        dimensions=registry_dimensions(tags)
        assert dimensions==source_dimensions==[2048,2048]
        platform_after=[tex.blueprint_get_size_x(),tex.blueprint_get_size_y()]
        u.log("STUDIO_CC0_TEXTURE_SOURCE "+json.dumps({"texture":tex.get_path_name(),"provider_dimensions":source_dimensions,
              "native_imported_dimensions":dimensions,"platform_size_before":platform_before,"platform_size_after":platform_after,
              "runtime_full_resolution_residency":"NOT_MEASURED"}))
        assert tex.get_editor_property("srgb")==srgb and tex.get_editor_property("compression_settings")==compress
        assert n.get_editor_property("sampler_type")==sample
        if name=="T_Normal":assert tex.get_editor_property("flip_green_channel")
        checked[name]={"native_texture":tex.get_path_name(),"actual_source_name":source_file.name,
                       "provider_dimensions":source_dimensions,"native_imported_dimensions":dimensions,
                       "platform_size_before":platform_before,"platform_size_after":platform_after,
                       "runtime_full_resolution_residency":"NOT_MEASURED"}
    motion=lib.get_material_property_input_node(mat,p.MP_WORLD_POSITION_OFFSET)
    if living:
        assert abs(mat.get_editor_property("opacity_mask_clip_value")-.3333)<.001
        assert isinstance(motion,u.MaterialExpressionCustom) and w.WIND==motion.get_editor_property("code").replace("\r","")
        assert abs(mat.get_editor_property("max_world_position_offset_displacement")-45.)<.01
        inputs=list(lib.get_inputs_for_material_expression(mat,motion))
        params={str(n.get_editor_property("parameter_name")):n for n in inputs if isinstance(n,u.MaterialExpressionScalarParameter)}
        for key,index in (("LivingGroundRootZ",20),("LivingGroundHeight",21),("LivingGroundRootX",22),("LivingGroundRootY",23)):
            assert params[key].get_editor_property("use_custom_primitive_data") and params[key].get_editor_property("primitive_data_index")==index
        collections=[n for n in inputs if isinstance(n,u.MaterialExpressionCollectionParameter)]
        assert len(collections)==1 and collections[0].get_editor_property("collection")==mpc
        assert str(collections[0].get_editor_property("parameter_name"))=="WindVelocity"
        assert lib.get_material_property_input_node(mat,p.MP_SUBSURFACE_COLOR)
    else:
        assert motion is None
    return {"material":mat.get_path_name(),"textures":checked,"masked_foliage":living,"rooted_WPO_connections_verified":living}

def main():
    import unreal as u
    work=Path(r"D:\UnwrittenLands")
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    assert root==Path(os.environ["UNWRITTEN_STUDIO_CC0_PROJECT"]).resolve()
    assert root.parent.parent==work and root.parent.name.startswith("StudioCC0Author-") and root.name=="Project"
    assert os.environ["UNWRITTEN_STUDIO_CC0_AUTHOR"]==EXPECTED_MANIFEST
    assert not (work/"gaming-mode.gate").exists() and not Path(os.environ["UNWRITTEN_STUDIO_CC0_YIELD"]).exists()
    original=root/"Saved/StudioCC0Author.json";fresh=root/"Saved/StudioCC0Fresh.json"
    assert not fresh.exists(),"Fresh verification receipt already exists"
    data=json.loads(original.read_text())
    assert data["status"]=="NATIVE_IMPORT_COMPLETE_REQUIRES_FRESH_VISUAL_MOTION_COLLISION_REVIEW" and data["source_manifest_sha256"]==EXPECTED_MANIFEST
    source=Path(os.environ["UNWRITTEN_STUDIO_CC0_SOURCE"])
    source_rows=native_specs(source,validate(source))
    specs={(r["id"],q["node"]):q for r in source_rows for q in r["meshes"]}
    assert len(data["rows"])==len(specs)==31
    files={q["package"]:q for q in data["private_files"]}
    assert len(files)==len(data["private_files"])
    sink=root/"Content/Foundry/StudioCC0"
    def seal():
        actual={p.relative_to(root).as_posix() for p in sink.rglob("*") if p.is_file()}
        assert actual==set(files)
        for name,q in files.items():
            p=root/name;assert p.resolve()==p and p.is_relative_to(sink) and p.stat().st_size==q["bytes"] and sha(p)==q["sha256"],name
    seal()
    mpc_file=root/"Content/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.uasset"
    assert mpc_file.resolve()==mpc_file and sha(mpc_file)==MPC_SHA
    lib=u.MaterialEditingLibrary;editor=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    assert editor is not None
    from importlib.util import spec_from_file_location,module_from_spec
    helper=Path(__file__).resolve().parents[1]/"Verdant"/"Lantern"/"LivingGroundWind.py"
    spec=spec_from_file_location("StudioCC0FreshWind",helper);w=module_from_spec(spec);spec.loader.exec_module(w)
    mpc=u.load_asset(MPC);assert isinstance(mpc,u.MaterialParameterCollection)
    assert "WindVelocity" in [str(x) for x in mpc.get_vector_parameter_names()]
    material_read={};verified=[];seen=set()
    for row in data["rows"]:
        assert not Path(os.environ["UNWRITTEN_STUDIO_CC0_YIELD"]).exists()
        key=(row["id"],row["source"]["node"]);assert key not in seen and row["source"]==specs[key];seen.add(key)
        a=u.load_asset(row["native_package"]);assert isinstance(a,u.StaticMesh)
        assert a.get_path_name()==row["native_package"]
        b=a.get_bounds();native=[2*b.box_extent.x,2*b.box_extent.y,2*b.box_extent.z]
        assert all(math.isfinite(x) and x>0 for x in native)
        assert all(abs(x-y)<.01 for x,y in zip(native,row["dimensions_cm"]))
        assert editor.get_lod_count(a)>=1 and editor.get_num_uv_channels(a,0)>=1
        assert a.get_num_triangles(0)==row["native_lod0_triangles"]==specs[key]["triangles"]
        sc,cc=editor.get_simple_collision_count(a),editor.get_convex_collision_count(a)
        assert sc==cc==0 and editor.get_collision_complexity(a)!=u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
        assert not editor.get_nanite_settings(a).get_editor_property("enabled"),"Unqualified Nanite derivative"
        mat=u.load_asset(row["native_material"]);assert row["native_material_slots"]>0
        slots=a.get_editor_property("static_materials");assert len(slots)==row["native_material_slots"]
        assert all(a.get_material(i)==mat for i in range(len(slots)))
        living=row["id"] in ("nettle_plant","moss_01","shrub_04","shrub_02")
        path=mat.get_path_name()
        if path not in material_read:material_read[path]=verify_material_graph(u,lib,mpc,w,mat,NATIVE_ROOT+"/"+row["id"],living)
        verified.append({**row,"fresh_bounds_cm":native,"fresh_lod0_triangles":a.get_num_triangles(0),
                         "fresh_simple_collision_count":sc,"fresh_convex_collision_count":cc,
                         "fresh_collision_complexity":str(editor.get_collision_complexity(a)),
                         "runtime_visual_contact_motion":"NOT_TESTED","admission":row["source"]["admission"]})
        u.log("STUDIO_CC0_FRESH_MESH "+a.get_path_name())
    assert seen==set(specs) and len(material_read)==6
    registry=u.AssetRegistryHelpers.get_asset_registry();registry.scan_paths_synchronous([NATIVE_ROOT,MPC.rsplit("/",1)[0],INTERCHANGE_PIPELINE.rsplit("/",1)[0]],True)
    options=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True,include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
    private_packages={"/Game/"+Path(name).relative_to("Content").with_suffix("").as_posix() for name in files if name.endswith(".uasset")}
    all_packages=private_packages|{MPC};dependency_edges={};visited=set();engine_dependency_seal={}
    def verify_builtin_interchange():
        # Actual texture asset import metadata contains this exact built-in
        # pipeline SoftObjectPath. Do not admit arbitrary plugin mounts.
        engine_dir=Path(u.Paths.convert_relative_path_to_full(u.Paths.engine_dir())).resolve()
        plugin=engine_dir/"Plugins/Interchange/Runtime"
        pipeline=plugin/"Content/Pipelines/DefaultTexturePipeline.uasset"
        descriptor=plugin/"Interchange.uplugin"
        assert pipeline.resolve()==pipeline and descriptor.resolve()==descriptor
        assert sha(pipeline)==INTERCHANGE_PIPELINE_SHA and sha(descriptor)==INTERCHANGE_DESCRIPTOR_SHA
        obj=u.load_asset(INTERCHANGE_PIPELINE)
        assert obj is not None and obj.get_path_name().split(".")[0]==INTERCHANGE_PIPELINE
        deps=sorted(str(x) for x in registry.get_dependencies(u.Name(INTERCHANGE_PIPELINE),options) or [])
        # Actual installed pipeline only refers to engine script classes.
        assert all(x.startswith("/Script/") for x in deps),deps
        engine_dependency_seal[INTERCHANGE_PIPELINE]={"sha256":INTERCHANGE_PIPELINE_SHA,
             "plugin_descriptor_sha256":INTERCHANGE_DESCRIPTOR_SHA,"native_asset":obj.get_path_name(),
             "dependencies":deps,"role":"existing engine Interchange texture import metadata"}
    for pack in sorted(all_packages):
        assert u.EditorAssetLibrary.does_asset_exist(pack),pack
        deps=sorted(str(x) for x in registry.get_dependencies(u.Name(pack),options) or [])
        for dep in deps:
            if dep.startswith("/Game/"):assert dep in all_packages,("unsealed private dependency",pack,dep)
            elif dep.startswith("/Script/"):pass
            elif dep.startswith("/Engine/"):assert u.EditorAssetLibrary.does_asset_exist(dep) or u.load_asset(dep),dep
            elif dep==INTERCHANGE_PIPELINE:
                if dep not in engine_dependency_seal:verify_builtin_interchange()
            else:raise ValueError("Unexpected plugin or external dependency "+dep)
        dependency_edges[pack]=deps;visited.update(deps)
    # Full package seal must be unchanged across a genuinely fresh editor open.
    seal();assert sha(mpc_file)==MPC_SHA
    receipt={"status":"FRESH_NATIVE_ASSET_GRAPH_AND_PACKAGE_SEAL_PASS_RUNTIME_UNQUALIFIED","source_manifest_sha256":EXPECTED_MANIFEST,
             "author_sha256":sha(original),"publication_authority":False,"native_rows":verified,"materials":material_read,
             "private_files":list(files.values()),"existing_external_game_dependency":{"package":MPC,"sha256":MPC_SHA},
             "dependency_edges":dependency_edges,"native_package_count":len(private_packages),"installed_engine_dependency_seals":engine_dependency_seal,
             "runtime_motion_contact_opacity_rendered":"NOT_RUN","new_runtime_registered":False}
    with fresh.open("x") as out:json.dump(receipt,out,indent=2)
    u.log("STUDIO_CC0_FRESH_COMPLETE meshes="+str(len(verified))+" materials="+str(len(material_read))+" packages="+str(len(private_packages)))
if __name__=="__main__":main()

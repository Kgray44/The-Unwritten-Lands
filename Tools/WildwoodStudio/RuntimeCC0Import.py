"""Authorized Unreal-Python source importer for a new private D: author project.

This script does not run on import. It creates no packages in original Reach,
normal runtime, or any existing published project. Native invocation requires
an exact designated private project and source manifest. No runtime registration
or assertion that the resulting assets passed visual review.
"""
from pathlib import Path
import os,sys,math,json
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CC0Source import validate,sha,EXPECTED_MANIFEST,NATIVE_ROOT
from FBXSourceTransform import native_specs
def main():
    import unreal as u
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    requested=Path(os.environ["UNWRITTEN_STUDIO_CC0_PROJECT"]).resolve()
    work=Path(r"D:\UnwrittenLands")
    assert root==requested and root.parent.parent==work and root.parent.name.startswith("StudioCC0Author-") and root.name=="Project"
    assert os.environ["UNWRITTEN_STUDIO_CC0_AUTHOR"]==EXPECTED_MANIFEST
    source=Path(os.environ["UNWRITTEN_STUDIO_CC0_SOURCE"])
    assert source.parent==work and source.name=="ForestArtCC0Candidates-20261224"
    rows=native_specs(source,validate(source))
    boundary=lambda: not (work/"gaming-mode.gate").exists() and not Path(os.environ["UNWRITTEN_STUDIO_CC0_YIELD"]).exists()
    assert boundary(),"Native author yield requested"
    sink=root/"Content/Foundry/StudioCC0"
    assert not sink.exists(),"Exact fresh private author namespace required; partial import is held for inspection"
    assert not (work/"gaming-mode.gate").exists()
    from importlib.util import spec_from_file_location,module_from_spec
    helper=Path(__file__).resolve().parents[1]/"Verdant"/"Lantern"/"LivingGroundWind.py"
    spec=spec_from_file_location("StudioCC0LivingGround",helper);w=module_from_spec(spec);spec.loader.exec_module(w)
    library=u.EditorAssetLibrary;tools=u.AssetToolsHelpers.get_asset_tools();lib=u.MaterialEditingLibrary
    editor=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    assert editor is not None,"Full private editor required for native mesh inspection"
    mpc=u.load_asset("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind")
    assert isinstance(mpc,u.MaterialParameterCollection),"Actual world wind collection missing; do not author motion stand-in"
    def task(file,folder,name=None,options=None):
        t=u.AssetImportTask()
        for k,v in {"filename":str(file),"destination_path":folder,"automated":True,"replace_existing":False,"save":False}.items():t.set_editor_property(k,v)
        if name:t.set_editor_property("destination_name",name)
        if options:t.set_editor_property("options",options)
        tools.import_asset_tasks([t])
        return [u.load_asset(x) for x in t.get_editor_property("imported_object_paths")]
    def texture(file,folder,name,usage):
        objects=task(file,folder,name)
        assert len(objects)==1 and isinstance(objects[0],u.Texture2D),file
        t=objects[0]
        t.set_editor_property("srgb",usage=="color")
        compression=u.TextureCompressionSettings
        t.set_editor_property("compression_settings",compression.TC_NORMALMAP if usage=="normal" else compression.TC_MASKS if usage=="mask" else compression.TC_DEFAULT)
        # Poly Haven original normal is OpenGL (+Y); Unreal consumes DirectX.
        # Do not bake or infer normal vectors from the preview image.
        if usage=="normal":t.set_editor_property("flip_green_channel",True)
        assert library.save_loaded_asset(t,False)
        return t
    def node(m,typ,**props):
        a=lib.create_material_expression(m,typ);assert a
        for k,v in props.items():a.set_editor_property(k,v)
        return a
    def prop(a,out,k):
        assert lib.connect_material_property(a,out,k)
    def link(a,out,b,pin):
        assert lib.connect_material_expressions(a,out,b,pin)
    def material(folder,name,tex,alive):
        m=tools.create_asset("M_"+name,folder,u.Material,u.MaterialFactoryNew())
        assert isinstance(m,u.Material)
        m.set_editor_property("two_sided",alive)
        m.set_editor_property("blend_mode",u.BlendMode.BLEND_MASKED if alive else u.BlendMode.BLEND_OPAQUE)
        m.set_editor_property("shading_model",u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE if alive else u.MaterialShadingModel.MSM_DEFAULT_LIT)
        p=u.MaterialProperty;s=u.MaterialSamplerType
        d=node(m,u.MaterialExpressionTextureSample,texture=tex["diffuse"],sampler_type=s.SAMPLERTYPE_COLOR)
        n=node(m,u.MaterialExpressionTextureSample,texture=tex["normal"],sampler_type=s.SAMPLERTYPE_NORMAL)
        arm=node(m,u.MaterialExpressionTextureSample,texture=tex["arm"],sampler_type=s.SAMPLERTYPE_MASKS)
        prop(d,"RGB",p.MP_BASE_COLOR);prop(n,"RGB",p.MP_NORMAL)
        # Official ARM source: R AO, G roughness, B metallic; linear, never sRGB.
        prop(arm,"R",p.MP_AMBIENT_OCCLUSION);prop(arm,"G",p.MP_ROUGHNESS);prop(arm,"B",p.MP_METALLIC)
        if alive:
            a=node(m,u.MaterialExpressionTextureSample,texture=tex["alpha"],sampler_type=s.SAMPLERTYPE_MASKS)
            prop(a,"R",p.MP_OPACITY_MASK)
            m.set_editor_property("opacity_mask_clip_value",.3333)
            transmission=node(m,u.MaterialExpressionMultiply)
            gain=node(m,u.MaterialExpressionConstant,r=.65)
            link(d,"RGB",transmission,"A");link(gain,"",transmission,"B")
            prop(transmission,"",p.MP_SUBSURFACE_COLOR)
            cp=lambda key,i:node(m,u.MaterialExpressionScalarParameter,parameter_name=key,default_value=0.,use_custom_primitive_data=True,primitive_data_index=i)
            pins=[("LocalCm",node(m,u.MaterialExpressionLocalPosition),"XYZ"),
                  ("RootZ",cp("LivingGroundRootZ",20),""),("PlantHeight",cp("LivingGroundHeight",21),""),
                  ("RootX",cp("LivingGroundRootX",22),""),("RootY",cp("LivingGroundRootY",23),""),
                  ("Clock",node(m,u.MaterialExpressionTime),""),
                  ("StemKind",node(m,u.MaterialExpressionConstant,r=3.),""),
                  ("WindVelocity",node(m,u.MaterialExpressionCollectionParameter,collection=mpc,parameter_name="WindVelocity"),"")]
            wind=node(m,u.MaterialExpressionCustom,code=w.WIND,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
            for key,expr,out in pins:
                lib.add_custom_input(wind,key);link(expr,out,wind,key)
            prop(wind,"",p.MP_WORLD_POSITION_OFFSET)
            m.set_editor_property("max_world_position_offset_displacement",45.)
        usage=u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES
        if not lib.has_material_usage(m,usage):lib.set_base_material_usage(m,usage,True)
        assert lib.has_material_usage(m,usage)
        errors=lib.recompile_material(m);assert not errors,errors
        assert library.save_loaded_asset(m,False)
        return m
    def bounds(mesh):
        b=mesh.get_bounds()
        e=b.box_extent;o=b.origin
        return {"dimensions_cm":[2*e.x,2*e.y,2*e.z],"min_z_cm":o.z-e.z,
                "center_cm":[o.x,o.y,o.z],"extent_cm":[e.x,e.y,e.z]}
    receipt={"status":"NATIVE_IMPORT_ONLY_NOT_QUALIFIED","source_manifest_sha256":EXPECTED_MANIFEST,"publication_authority":False,"rows":[]}
    receipt_path=root/"Saved/StudioCC0Author.json"
    for row in rows:
        assert boundary(),"Native author yield requested before asset group"
        aid=row["id"];provider=source/aid
        folder=NATIVE_ROOT+"/"+aid
        living=aid in ("nettle_plant","moss_01","shrub_04","shrub_02")
        # FBX has four independent shrub04 pieces (unlike grouped glTF).
        # Alternate log LOD sources are recorded but never active scene variants.
        tex={k:texture(provider/"textures"/(aid+"_"+suffix),folder+"/Textures","T_"+name,usage)
            for k,suffix,name,usage in [("diffuse","diff_2k.jpg","Diffuse","color"),
             ("normal","nor_gl_2k.exr","Normal","normal"),("arm","arm_2k.png","ARM","mask")]}
        if living:tex["alpha"]=texture(provider/"textures"/(aid+"_alpha_2k.png"),folder+"/Textures","T_Alpha","mask")
        m=material(folder+"/Materials",aid,tex,living)
        ui=u.FbxImportUI()
        for k,v in {"automated_import_should_detect_type":False,"mesh_type_to_import":u.FBXImportType.FBXIT_STATIC_MESH,
                    "import_mesh":True,"import_as_skeletal":False,"import_materials":False,"import_textures":False}.items():ui.set_editor_property(k,v)
        cfg=ui.get_editor_property("static_mesh_import_data")
        for k,v in {"combine_meshes":False,"auto_generate_collision":False,"build_nanite":False,
                    "normal_import_method":u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,"remove_degenerates":False,"convert_scene":True,
                    "convert_scene_unit":True,"import_uniform_scale":1.,
                    # Actual provider nodes contain scale 100 even though the
                    # FBX header is centimeters. Baking native author transforms
                    # applies the source scale and rotation exactly once; the
                    # layout translation is removed only by ordinary seating.
                    "transform_vertex_to_absolute":True}.items():cfg.set_editor_property(k,v)
        meshes=task(provider/(aid+"_2k.fbx"),folder+"/StaticMeshes",options=ui)
        assert len(meshes)==len(row["meshes"]) and all(isinstance(x,u.StaticMesh) for x in meshes),(aid,[str(x) for x in meshes])
        matched=[]
        for spec in row["meshes"]:
            candidates=[a for a in meshes if a.get_name().casefold().endswith(spec["node"].casefold())]
            if len(candidates)!=1:raise ValueError("FBX source mesh name mismatch "+spec["node"])
            a=candidates[0];assert a not in matched;matched.append(a)
            assert boundary(),"Native author yield requested before saving mesh"
            assert editor.get_simple_collision_count(a)==0 and editor.get_convex_collision_count(a)==0
            assert editor.get_collision_complexity(a)!=u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
            assert editor.get_lod_count(a)>=1 and editor.get_num_uv_channels(a,0)>=1
            assert a.get_num_triangles(0)==spec["triangles"],(a.get_name(),a.get_num_triangles(0),spec["triangles"])
            b=bounds(a);measured=b["dimensions_cm"];expected=spec["source_dimensions_cm"]
            assert all(math.isfinite(x) and x>0 for x in measured),a.get_name()
            dim_a=sorted(measured[:2])+measured[2:];dim_b=sorted(expected[:2])+expected[2:]
            # Independent actual source geometry: reject double unit conversion,
            # orientation mismatch, joined artwork or arbitrary uniform stretching.
            if any(abs(x-y)>max(.15,.05*y) for x,y in zip(dim_a,dim_b)):raise ValueError("native dimensions disagree with actual source: "+str((a.get_name(),measured,expected)))
            slots=a.get_editor_property("static_materials")
            assert len(slots)>0
            for index in range(len(slots)):a.set_material(index,m);assert a.get_material(index)==m
            assert library.save_loaded_asset(a,False)
            b.update({"source":spec,"native_package":a.get_path_name(),"native_material":m.get_path_name(),
                      "native_material_slots":len(slots),"native_lod0_triangles":a.get_num_triangles(0),
                      "native_simple_collision_count":editor.get_simple_collision_count(a),"native_convex_collision_count":editor.get_convex_collision_count(a),
                      "collision":"only separately qualified runtime geometry may create blocking bodies",
                      "wind":"existing world MPC + CPD slots 20..23; rendered root/frond proof required" if living else "stationary opaque scanned source"})
            receipt["rows"].append({"id":aid,**b})
        receipt_path.write_text(json.dumps(receipt,indent=2))
    assert boundary(),"Native author yield requested before sealing"
    # Never upload binary packages. Receipt hashes allow a separate private
    # dependency-closed transfer and fresh native review before registration.
    files=[]
    for path in sorted(x for x in sink.rglob("*") if x.is_file()):
        assert path.resolve()==path and path.suffix in (".uasset",".uexp",".ubulk",".uptnl"),path
        files.append({"package":path.relative_to(root).as_posix(),"bytes":path.stat().st_size,"sha256":sha(path)})
    assert files
    receipt["private_files"]=files;receipt["status"]="NATIVE_IMPORT_COMPLETE_REQUIRES_FRESH_VISUAL_MOTION_COLLISION_REVIEW"
    receipt_path.write_text(json.dumps(receipt,indent=2));u.log("STUDIO_CC0_NATIVE_IMPORT_COMPLETE "+str(len(receipt["rows"])))
if __name__=="__main__":main()

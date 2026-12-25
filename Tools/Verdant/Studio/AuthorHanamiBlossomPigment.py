"""Derivative MIC/Texture2D only. Never write original source or runtime.
Requires separately reviewed source color receipt and isolated migrated
PVE-disabled project with exact private package admission.
"""
from pathlib import Path
import hashlib,json,os,sys
import unreal as u
R=Path(r"D:\UnwrittenLands");root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==R/"StudioHanamiBlossomPigmentAuthor01"
mode=os.environ["HANAMI_BLOSSOM_PIGMENT_PHASE"];assert mode in ("author","fresh")
assert "-asynctexturecompilation=0" in u.SystemLibrary.get_command_line().split()
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"Lantern"))
import GrassDurable as h
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def read(p):return json.loads(p.read_bytes())
def canon(x):return json.loads(json.dumps(x,sort_keys=True))
admission=root/"Admission.json";assert sha(admission)==os.environ["HANAMI_BLOSSOM_PIGMENT_ADMISSION_SHA256"];a=read(admission)
assert a["status"]=="ROOT_REVIEWED_HANAMI_ARTIST_PETAL_ONLY_NATIVE_SOURCES" and not a["release_eligible"]
source=Path(a["source_color_receipt"]);assert sha(source)==a["source_color_receipt_sha256"];r=read(source)
assert r["status"]=="ARTIST_PETAL_ONLY_COLOR_STUDY_NOT_NATIVE_OR_AUTHENTIC_CULTIVAR" and not r["native_render"] and not r["publication_authority"]
folder="/Game/Foundry/StudioHanami/Blossom/PigmentStudy"
outdir=root/"Content/Foundry/StudioHanami/Blossom/PigmentStudy"
out=root/"Saved/HanamiBlossomPigment";receipt=out/(mode+".json")
assert not receipt.exists()
ea=u.EditorAssetLibrary;lib=u.MaterialEditingLibrary;tools=u.AssetToolsHelpers.get_asset_tools()
parent="/Game/Megaplant_Library/RuntimeMaterials/SampleAssets/Materials/MasterMaterials/MA_Foliage_Trees.MA_Foliage_Trees"
source_mi="/Game/Megaplant_Library/Tree_Yoshino_Cherry/Materials/MI_Yoshino_Cherry_01_Foliage"
source_petal="/Game/Foundry/StudioHanami/Blossom/LoosePetals/MI_YoshinoLoosePetalSource"
source_color="/Game/Megaplant_Library/Tree_Yoshino_Cherry/Textures/T_Yoshino_Cherry_01_Foliage_CA"
source_normal="/Game/Megaplant_Library/Tree_Yoshino_Cherry/Textures/T_Yoshino_Cherry_01_Foliage_NT"
def original_map():
    return {p.relative_to(root).as_posix():sha(p) for p in (root/"Content").rglob("*.uasset") if not p.is_relative_to(outdir)}
assert original_map()==a["original_package_sha256"]
if mode=="author":assert not outdir.exists() and not out.exists();out.mkdir(parents=True)
else:prior=read(out/"author.json");assert prior["status"]=="ARTIST_PIGMENT_AUTHORED_PENDING_FRESH" and prior["source_color_receipt_sha256"]==sha(source)
source_texture=u.load_asset(source_color);assert isinstance(source_texture,u.Texture2D)
SETTINGS=("srgb","compression_settings","compression_no_alpha","max_texture_size","mip_gen_settings","lod_group","lod_bias","filter","address_x","address_y","never_stream","virtual_texture_streaming","power_of_two_mode","use_legacy_gamma","do_scale_mips_for_alpha_coverage","adjust_brightness","adjust_brightness_curve","adjust_vibrance","adjust_saturation","adjust_rgb_curve","adjust_hue","adjust_min_alpha","adjust_max_alpha","flip_green_channel")
def settings(t):return {k:str(t.get_editor_property(k)) for k in SETTINGS}
def tags(t):
    keys=("Dimensions","HasAlphaChannel","Format","SourceFormat","IsSourceValid","PowerOfTwoMode","MipGenSettings","MaxTextureSize")
    reg=u.AssetRegistryHelpers.get_asset_registry();reg.scan_paths_synchronous([t.get_path_name().rsplit("/",1)[0]],True)
    v={str(k):str(x) for k,x in ea.get_tag_values(t.get_path_name()).items()}
    assert all(k in v and v[k] not in ("","Unknown","PF_Unknown") for k in keys)
    result={k:v[k] for k in keys}
    assert result["Dimensions"]=="4096x4096" and result["IsSourceValid"]=="True" and result["HasAlphaChannel"]=="True"
    x=getattr(t,"blueprint_get_size_x",None) or getattr(t,"get_size_x",None)
    y=getattr(t,"blueprint_get_size_y",None) or getattr(t,"get_size_y",None)
    assert callable(x) and callable(y) and x()==y()==4096
    return result
def stable_tags(t):
    # Compare genuine synchronous platform state, never normalize format.
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    rows=[]
    for i in range(3):
        assert u.SystemLibrary.get_console_variable_string_value("Editor.AsyncTextureCompilation")=="0" and u.SystemLibrary.get_console_variable_int_value("Editor.AsyncTextureCompilation")==0
        u.SystemLibrary.execute_console_command(world,"Editor.AsyncTextureCompilationFinishAll")
        assert u.SystemLibrary.get_console_variable_int_value("Editor.AsyncTextureCompilation")==0
        row=tags(t);rows.append(row)
        u.log("STUDIO_HANAMI_PIGMENT_SETTLED_NATIVE "+json.dumps(dict(texture=t.get_path_name(),sample=i,tags=row),sort_keys=True))
    assert rows[0]==rows[1]==rows[2]
    return rows[0]
source_settings=settings(source_texture);source_tags=stable_tags(source_texture)
def sig(mi):
    assert mi.get_editor_property("parent").get_path_name()==parent
    return canon(dict(base=h.base_snapshot(mi),surface=h.effective_surface(mi,lib),effective={k:str(h.effective_base(mi,k,u))for k in ("blend_mode","two_sided","shading_model","opacity_mask_clip_value")},usage={k:bool(lib.has_material_usage(mi,getattr(u.MaterialUsage,k))) for k in ("MATUSAGE_INSTANCED_STATIC_MESHES","MATUSAGE_SKELETAL_MESH","MATUSAGE_NANITE","MATUSAGE_NANITE_ASSEMBLIES")}))
rows={}
for arm in ("Blush","Pale"):
    art=source.parent/("YoshinoArtist"+arm+".png");assert sha(art)==r["arms"][arm]["private_output_sha256"] and r["arms"][arm]["alpha_bytes_unchanged"] and r["arms"][arm]["nonpetal_bytes_unchanged"]
    name="T_YoshinoArtist"+arm;path=folder+"/"+name
    if mode=="author":
        assert not ea.does_asset_exist(path);task=u.AssetImportTask()
        for k,v in dict(filename=str(art),destination_path=folder,destination_name=name,automated=True,replace_existing=False,save=False).items():task.set_editor_property(k,v)
        tools.import_asset_tasks([task])
    t=u.load_asset(path);assert isinstance(t,u.Texture2D)
    if mode=="author":
        for k in SETTINGS:t.set_editor_property(k,source_texture.get_editor_property(k))
        assert ea.save_loaded_asset(t,False)
    assert t.get_path_name()==path+"."+name and settings(t)==source_settings and stable_tags(t)==source_tags
    for label,orig in (("Canopy",source_mi),("LoosePetal",source_petal)):
        mi=u.load_asset(orig);assert isinstance(mi,u.MaterialInstanceConstant);old=sig(mi)
        assert old["surface"]["texture"]["Base Color"]==source_texture.get_path_name() and old["surface"]["texture"]["Normal"]==u.load_asset(source_normal).get_path_name()
        dest=folder+"/MI_YoshinoArtist"+arm+label
        if mode=="author":
            assert not ea.does_asset_exist(dest);new=ea.duplicate_asset(orig,dest)
            assert lib.set_material_instance_texture_parameter_value(new,"Base Color",t);lib.update_material_instance(new)
            assert ea.save_loaded_asset(new,False)
        else:new=u.load_asset(dest)
        expected=canon(old);expected["surface"]["texture"]["Base Color"]=t.get_path_name()
        actual=sig(new);assert actual==expected and sig(mi)==old,(label,arm)
        rows[arm+label]=dict(source=mi.get_path_name(),derived=new.get_path_name(),actual_surface=actual,source_surface=old,texture_tags=source_tags,texture_settings=source_settings,only_base_color_changed=True)
files={p.relative_to(root).as_posix():sha(p) for p in outdir.glob("*.uasset")};assert len(files)==6 and len(rows)==4 and original_map()==a["original_package_sha256"]
if mode=="fresh":assert rows==prior["materials"] and files==prior["new_packages"]
result=dict(status="ARTIST_PIGMENT_AUTHORED_PENDING_FRESH" if mode=="author" else "FRESH_NATIVE_ARTIST_BLOSSOM_PIGMENT_PARITY_PASS_PENDING_OPTICAL",source_color_receipt_sha256=sha(source),new_packages=files,materials=rows,original_unchanged=True,actual_native_optical=False,authentic_cultivar=False,release_eligible=False,publication_authority=False)
if mode=="fresh":result["author_receipt_sha256"]=sha(out/"author.json")
with receipt.open("x",encoding="utf8") as f:json.dump(result,f,indent=2)
u.log("STUDIO_HANAMI_ARTIST_PIGMENT "+result["status"])

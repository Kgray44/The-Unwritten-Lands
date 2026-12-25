"""Read-only future diagnosis of native original Yoshino CA effective format.
Never relax the previous author gate; source alpha and GPU format are distinct.
No texture import, graph edit, material save, or derivative creation.
"""
from pathlib import Path
import hashlib,json,os
import unreal as u
R=Path(r"D:\UnwrittenLands");root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==R/"StudioHanamiBlossomPigmentReadOnly03"
assert "-asynctexturecompilation=0" in u.SystemLibrary.get_command_line().split()
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
a=root/"Admission.json";assert sha(a)==os.environ["HANAMI_BLOSSOM_PIGMENT_ADMISSION_SHA256"]
admission=json.loads(a.read_bytes());assert admission["status"]=="ROOT_REVIEWED_HANAMI_ARTIST_PETAL_ONLY_NATIVE_SOURCES"
def content():return {p.relative_to(root).as_posix():sha(p)for p in (root/"Content").rglob("*.uasset")}
assert content()==admission["original_package_sha256"]
color=Path(admission["source_color_receipt"]);assert sha(color)==admission["source_color_receipt_sha256"]
source="/Game/Megaplant_Library/Tree_Yoshino_Cherry/Textures/T_Yoshino_Cherry_01_Foliage_CA"
t=u.load_asset(source);assert isinstance(t,u.Texture2D)
ea=u.EditorAssetLibrary;reg=u.AssetRegistryHelpers.get_asset_registry()
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
rows=[]
for i in range(3):
    assert u.SystemLibrary.get_console_variable_int_value("Editor.AsyncTextureCompilation")==0
    u.SystemLibrary.execute_console_command(world,"Editor.AsyncTextureCompilationFinishAll")
    assert u.SystemLibrary.get_console_variable_int_value("Editor.AsyncTextureCompilation")==0
    reg.scan_paths_synchronous([source.rsplit("/",1)[0]],True)
    tags={str(k):str(v) for k,v in ea.get_tag_values(t.get_path_name()).items()}
    x=getattr(t,"blueprint_get_size_x",None)or getattr(t,"get_size_x",None)
    y=getattr(t,"blueprint_get_size_y",None)or getattr(t,"get_size_y",None)
    dims=[int(x()),int(y())] if callable(x)and callable(y)else None
    settings={k:str(t.get_editor_property(k))for k in ("srgb","compression_settings","compression_no_alpha","max_texture_size","mip_gen_settings","lod_group","lod_bias","never_stream","virtual_texture_streaming")}
    row=dict(tags=tags,native_dimensions=dims,settings=settings)
    # Log the actual failing field before any qualification check. Registry
    # HasAlphaChannel means GPU format capacity, not source alpha content.
    u.log("STUDIO_HANAMI_PIGMENT_SOURCE_READ_ONLY "+json.dumps(dict(pass_index=i,**row),sort_keys=True));rows.append(row)
assert rows[0]==rows[1]==rows[2],"Actual source platform readback not stable"
assert content()==admission["original_package_sha256"]
v=rows[0]["tags"];out=dict(status="ACTUAL_ORIGINAL_PIGMENT_TEXTURE_READBACK_NOT_AUTHOR_QUALIFICATION",actual_source=source,actual_native_readbacks=rows,old_author_predicates={"dimensions":v.get("Dimensions")=="4096x4096","valid_source":v.get("IsSourceValid")=="True","gpu_format_can_store_alpha":v.get("HasAlphaChannel")=="True"},original_packages_unchanged=True,author_gate_relaxed=False,release_eligible=False,publication_authority=False)
output=Path(os.environ["HANAMI_BLOSSOM_READ_ONLY_RECEIPT"]).resolve()
assert output.parent==R/"Evidence" and not output.exists()
with output.open("x",encoding="utf8") as f:json.dump(out,f,indent=2)
u.log("STUDIO_HANAMI_PIGMENT_SOURCE_READ_ONLY COMPLETE")

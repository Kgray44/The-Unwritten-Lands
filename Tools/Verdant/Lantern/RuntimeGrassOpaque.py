"""Copy opaque grass MIC only after exact source alpha=1 and native PBR audit."""
from pathlib import Path
import hashlib,json,os,re,shutil,sys,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r'D:\UnwrittenLands\Wildwood-Lantern-Hollow')
assert os.environ.get('UNWRITTEN_LANTERN_ECOLOGY_AUTHOR')=='1','Exclusive native author admission required'
assert not (root.parent/'lantern-private-installed.json').exists(),'Private installation lease remains active'
sys.path.insert(0,str(root/'Tools/Verdant/Lantern'))
from GrassOpacity import inspect,SOURCE,DERIVED
source_scan=Path(r'C:\Users\kkids\Documents\ChatGPT\The Unwritten Lands\Reach\Scans\Grass')
proof=inspect(source_scan)
lib=u.MaterialEditingLibrary;assets=u.EditorAssetLibrary;tools=u.AssetToolsHelpers.get_asset_tools()
rootdir=root/'Saved/LanternPrivate';rp=rootdir/'receipt.json';receipt=json.loads(rp.read_text());rows={r['package']:r for r in receipt['files']}
file=lambda p:root/'Content'/Path(p.removeprefix('/Game/')+'.uasset');sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
srcfile=file(SOURCE);row=rows[srcfile.relative_to(root).as_posix()];before_sha=sha(srcfile)
assert before_sha==row['sha256'] and srcfile.stat().st_size==row['bytes']
assert not assets.does_asset_exist(DERIVED) and not file(DERIVED).exists() and 'runtime_grass_opaque' not in receipt,'Unexpected preexisting derived grass; do not overwrite'
source=u.load_asset(SOURCE);assert isinstance(source,u.MaterialInstanceConstant)

def effective_base(mat,name):
    while isinstance(mat,u.MaterialInstanceConstant):
        overrides=mat.get_editor_property('base_property_overrides')
        if overrides.get_editor_property('override_'+name):return overrides.get_editor_property(name)
        mat=mat.get_editor_property('parent');assert mat
    assert isinstance(mat,u.Material)
    return mat.get_editor_property(name)

assert effective_base(source,'blend_mode')==u.BlendMode.BLEND_TRANSLUCENT
assert bool(effective_base(source,'two_sided')),'Native source lost authored double-sidedness'

# All effective source surface parameters (not guesses about material names).
def effective(mat):
    values={}
    for kind,names,value in (('scalar',lib.get_scalar_parameter_names,lib.get_material_instance_scalar_parameter_value),
            ('vector',lib.get_vector_parameter_names,lib.get_material_instance_vector_parameter_value),
            ('texture',lib.get_texture_parameter_names,lib.get_material_instance_texture_parameter_value),
            ('static_switch',lib.get_static_switch_parameter_names,lib.get_material_instance_static_switch_parameter_value)):
        data={}
        for name in names(mat):
            v=value(mat,name)
            if kind=='vector':v=[v.r,v.g,v.b,v.a]
            elif kind=='texture':v=v.get_path_name() if v else None
            data[str(name)]=v
        values[kind]=data
    return values

pbr=effective(source)
# Unreal's glTF importer synthesizes a combined RGB/alpha texture even
# though the source JPEG has no alpha. The native exported alpha channel
# must be proved opaque too; source glTF metadata alone is insufficient.
from GrassOpacity import prove_png_alpha
native_texture='/Game/Foundry/Scans/Grass/grass_medium_01_2k/Textures/grass_medium_01_diff-grass_medium_01_alpha'
base_tex={k:v for k,v in pbr['texture'].items() if v and v.split('.')[0]==native_texture}
assert base_tex,('Native material did not bind actual combined source RGB/alpha color',pbr['texture'])
tex=u.load_asset(native_texture);assert isinstance(tex,u.Texture2D)
texfile=file(native_texture);texrow=rows[texfile.relative_to(root).as_posix()]
texture_hash='8c8f7133b8fd0fb78c5def206b383ddcaa0dfd42540fcb6458572d1e129786bc'
assert sha(texfile)==texrow['sha256']==texture_hash and texfile.stat().st_size==texrow['bytes']
# Native RGBA export from the exact read-only D3D12 material audit; this
# audit preceded Aspen and remains valid only while source hash is exact.
auditdir=rootdir/'VibrancyAudit-2044d92f8cb2955b'
auditfile=auditdir/'material-audit.json'
assert sha(auditfile)=='17a8411788ec41f2f7fd48567deeb9288cea21c29fecf4406c2eeecc137b252f'
audit=json.loads(auditfile.read_text());assert audit['receipt_sha256']=='2044d92f8cb2955b8172c01088d2f3f9907480e43f943960617009eac088156a'
assert audit['private_source_packages_unchanged'] and not audit['errors']
record=audit['exports'][native_texture]
export=auditdir/record['file']
assert export.parent==auditdir and export.name=='a07c9c221b-grass_medium_01_diff-grass_medium_01_alpha.png'
export_hash='1d8e2055ee0616067b9ae6a73120d4ccc164652271739e7ab38447331a56f6a8'
assert sha(export)==record['sha256']==export_hash and export.stat().st_size==record['bytes']
alpha=prove_png_alpha(export.read_bytes())
assert alpha=={'width':2048,'height':2048,'pixels':4194304,'minimum':255,'maximum':255,'explicit_alpha_bits':8}
# A differently transparent foliage texture from the same exporter guards
# against exporter-wide forced opacity (intentionally inspect exact alpha).
control='/Game/Megaplant_Library/Tree_Norway_Spruce/Textures/T_Norway_Spruce_Foliage_01_CA'
control_record=audit['exports'][control];control_png=auditdir/control_record['file']
assert control_png.parent==auditdir
assert sha(control_png)==control_record['sha256']=='02b6c07abef797baae1cc44c653457ed6a71d22357468d429dc2a366caf9ad87'
control_alpha=prove_png_alpha(control_png.read_bytes())
assert control_alpha['minimum']<255 and control_alpha['maximum']==255
proof.update(native_alpha=alpha,native_texture=native_texture,native_texture_sha256=texture_hash,native_alpha_export_sha256=export_hash,native_alpha_export_format='PNG_RGBA8',native_export_transparent_control=control_alpha,native_alpha_audit_sha256=sha(auditfile))
u.log(f'LANTERN_GRASS_NATIVE_ALPHA verified_opaque=1 pixels={alpha["pixels"]} minimum=255 maximum=255 png_rgba=1 control_min={control_alpha["minimum"]}')
for k,v in pbr['texture'].items() if v and v.split('.')[0]==native_texture}
assert base_tex,('Native material did not bind actual combined source RGB/alpha color',pbr['texture'])
tex=u.load_asset(native_texture);assert isinstance(tex,u.Texture2D)
texfile=file(native_texture);texrow=rows[texfile.relative_to(root).as_posix()]
assert sha(texfile)==texrow['sha256'] and texfile.stat().st_size==texrow['bytes']
export=rootdir/('grass-native-alpha-'+sha(rp)[:16]+'.tga');assert not export.exists()
task=u.AssetExportTask();task.set_editor_property('object',tex);task.set_editor_property('filename',str(export));task.set_editor_property('automated',True);task.set_editor_property('prompt',False);task.set_editor_property('replace_identical',False);task.set_editor_property('exporter',u.TextureExporterTGA())
assert u.Exporter.run_asset_export_task(task) and export.is_file(),'Native combined color texture export failed'
alpha=prove_tga_alpha(export.read_bytes())
assert alpha['minimum']==255 and alpha['maximum']==255,('Native grass transparency must not be discarded',alpha)
proof.update(native_alpha=alpha,native_texture=native_texture,native_texture_sha256=sha(texfile),native_alpha_export_sha256=sha(export))
u.log(f'LANTERN_GRASS_NATIVE_ALPHA verified_opaque=1 pixels={alpha["pixels"]} minimum=255 maximum=255')
for k,v in pbr['vector'].items():
    if re.sub(r'[^a-z]','',k.lower()) in ('basecolorfactor','basecolor','albedofactor'):
        assert abs(v[-1]-1.)<.0001,('Unexpected native alpha factor',k,v)
for k,v in pbr['scalar'].items():
    if re.sub(r'[^a-z]','',k.lower()) in ('opacity','opacityfactor','alpha','alphafactor','opacityscale'):
        assert abs(v-1.)<.0001,('Unexpected native alpha scalar',k,v)
usage=u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES;nanite=u.MaterialUsage.MATUSAGE_NANITE
assert lib.has_material_usage(source,usage)
original_props=source.get_editor_property('base_property_overrides');parent=source.get_editor_property('parent')
original_shading=effective_base(source,'shading_model');original_two=effective_base(source,'two_sided')
backup=rootdir/('GrassOpaqueRollback-'+sha(rp)[:16]);backup.mkdir(exist_ok=False)
shutil.copy2(rp,backup/'receipt.json');assert sha(rp)==sha(backup/'receipt.json')
(backup/'rollback.json').write_text(json.dumps({'prior_receipt_sha256':sha(rp),'prior_source_sha256':before_sha,'new_package':str(file(DERIVED))},indent=2))
target=tools.duplicate_asset(DERIVED.rsplit('/',1)[1],DERIVED.rsplit('/',1)[0],source)
assert isinstance(target,u.MaterialInstanceConstant) and target!=source and target.get_editor_property('parent')==parent
assert effective(target)==pbr
props=target.get_editor_property('base_property_overrides')
props.set_editor_property('override_blend_mode',True);props.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
target.set_editor_property('base_property_overrides',props);lib.update_material_instance(target)
assert effective_base(target,'blend_mode')==u.BlendMode.BLEND_OPAQUE
assert effective_base(source,'blend_mode')==u.BlendMode.BLEND_TRANSLUCENT
assert effective_base(target,'two_sided')==original_two and effective_base(target,'shading_model')==original_shading
assert effective(target)==pbr and target.get_editor_property('parent')==parent
assert lib.has_material_usage(target,usage) and lib.has_material_usage(target,nanite)==lib.has_material_usage(source,nanite)
# Compare every other base-property against the source by reverting only the
# local *copy* of the two overridden fields; never write this copy to UObject.
restored=target.get_editor_property('base_property_overrides')
restored.set_editor_property('override_blend_mode',original_props.get_editor_property('override_blend_mode'))
restored.set_editor_property('blend_mode',original_props.get_editor_property('blend_mode'))
clean=lambda v:re.sub(r' \(0x[0-9A-Fa-f]+\)','',str(v))
assert clean(restored)==clean(original_props),'Unrelated base property changed'
assert assets.save_loaded_asset(target,False)
registry=u.AssetRegistryHelpers.get_asset_registry();registry.scan_files_synchronous([str(file(DERIVED))],True)
opts=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True,include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
work=[DERIVED];seen=set();missing=[]
while work:
    p=work.pop()
    if p in seen:continue
    seen.add(p)
    for depname in registry.get_dependencies(u.Name(p),opts) or []:
        dep=str(depname)
        if dep.startswith('/Script/'):continue
        if not assets.does_asset_exist(dep) and not u.load_asset(dep):missing.append((p,dep))
        if dep.startswith('/Game/'):work.append(dep)
assert not missing,missing
assert before_sha==sha(srcfile) and effective(source)==pbr
p=file(DERIVED);rel=p.relative_to(root).as_posix();rows[rel]={'package':rel,'bytes':p.stat().st_size,'sha256':sha(p),'source_sha256':before_sha,'source_bytes':srcfile.stat().st_size,'derived':True,'derivation':'Exact source grass MIC opacity-only correction: RGB JPEG and all 17 native polygon meshes have alpha 1'}
receipt['files']=list(rows.values());receipt['bytes']=sum(x['bytes'] for x in rows.values())
receipt['runtime_grass_opaque']={**proof,'source_package':SOURCE,'derived_package':DERIVED,'source_sha256':before_sha,'runtime_sha256':sha(p),
    'native_source_blend':'TRANSLUCENT','native_derived_blend':'OPAQUE','parameter_overrides_preserved':True,'two_sided_preserved':True,'shading_model_preserved':True,
    'instanced_static_meshes':True,'nanite_usage_preserved':True,'source_package_unchanged':True,'dependency_packages_checked':len(seen),'missing_dependencies':missing}
pending=rp.with_suffix('.pending');assert not pending.exists();pending.write_text(json.dumps(receipt,indent=2));pending.replace(rp)
(rootdir/('grass-opaque-pbr-'+sha(rp)[:16]+'.json')).write_text(json.dumps({'source':SOURCE,'derived':DERIVED,'native_effective_surface':pbr,'proof':proof},indent=2))
u.log('LANTERN_GRASS_OPAQUE_AUTHOR source_alpha=1 native_source=TRANSLUCENT native_derived=OPAQUE overrides_preserved=1 source_geometry_unchanged=1')

"""Read-only native author audit of effective actual source PBR materials.

Run only in the same exclusive private author slot. Texture exports, when
explicitly requested, stay inside a private Saved evidence folder. Never
save a material, source package, mesh, texture, or replace stage receipt.
"""
from pathlib import Path
import hashlib,json,os,re,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r'D:\UnwrittenLands\Wildwood-Lantern-Hollow')
assert os.environ.get('UNWRITTEN_LANTERN_ECOLOGY_AUTHOR')=='1','Exclusive private native audit admission required'
assert not (root.parent/'lantern-private-installed.json').exists(),'Private installation lease remains active'
stage=root/'Saved/LanternPrivate';rp=stage/'receipt.json';receipt_bytes=rp.read_bytes();receipt=json.loads(receipt_bytes)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
manifest=json.loads((root/'Tools/Verdant/Lantern/Palette.json').read_text())
lib=u.MaterialEditingLibrary
# Native mesh slots, not guessed material names. Include both effective
# source material and the exact current rooted runtime material for Alder.
roles=('Alder','Sapling','Spruce','SpruceSapling','Grass','Fern','Moss','Roots','Log','Stump','Flower')
materials={};owners={}
for role in roles:
    for item in manifest['palette'].get(role,[]):
        mesh=u.load_asset(item['package']);assert isinstance(mesh,(u.StaticMesh,u.SkeletalMesh)),item
        slots=mesh.get_editor_property('static_materials' if isinstance(mesh,u.StaticMesh) else 'materials')
        for slot in slots:
            mat=slot.material_interface;assert mat,item
            path=mat.get_path_name().split('.')[0];materials[path]=mat;owners.setdefault(path,set()).add(role)
            if path=='/Game/Foundry/Scans/Grass/grass_medium_01_2k/Materials/grass_medium_01':
                runtime='/Game/Foundry/RuntimeFoliage/MI_LanternGrassOpaque'
                derived=u.load_asset(runtime) if u.EditorAssetLibrary.does_asset_exist(runtime) else None
                if derived:materials[runtime]=derived;owners.setdefault(runtime,set()).add(role)
            if path.startswith('/Game/BlackAlder/Materials/SimpleWind/'):
                runtime='/Game/BlackAlder/RuntimeWind/'+mat.get_name();derived=u.load_asset(runtime)
                if derived:materials[runtime]=derived;owners.setdefault(runtime,set()).add(role)

out=stage/('VibrancyAudit-'+hashlib.sha256(receipt_bytes).hexdigest()[:16]);out.mkdir(exist_ok=False)
export=os.environ.get('UNWRITTEN_LANTERN_COLOR_EXPORT')=='1';exports={};errors=[];inspected=set()
file=lambda p:root/'Content'/Path(p.removeprefix('/Game/')+'.uasset')
ledger={r['package']:r for r in receipt['files']}
def check(pack):
    p=file(pack);row=ledger.get(p.relative_to(root).as_posix());assert row and p.stat().st_size==row['bytes'] and sha(p)==row['sha256'],('Receipt source changed',pack)
    inspected.add(pack)

def primitive(v):
    if isinstance(v,u.LinearColor):return [v.r,v.g,v.b,v.a]
    if isinstance(v,(int,float,bool,str)):return v
    return str(v)

def texture_info(tex):
    if not tex:return None
    pack=tex.get_path_name().split('.')[0]
    info={'package':pack}
    if pack.startswith('/Game/'):check(pack)
    for key in ('srgb','compression_settings','virtual_texture_streaming','lod_group'):
        try:info[key]=primitive(tex.get_editor_property(key))
        except Exception as exc:info[key+'_unavailable']=str(exc)
    if isinstance(tex,u.Texture2D):
        try:info['size']=[tex.blueprint_get_size_x(),tex.blueprint_get_size_y()]
        except Exception as exc:info['size_unavailable']=str(exc)
    return info


def export_color(tex,info):
    pack=info['package']
    if pack in exports:return
    # Only actual identified base-color inputs, no mask/normal/packed data.
    if not isinstance(tex,u.Texture2D) or not pack.startswith(('/Game/BlackAlder/Textures/','/Game/Megaplant_Library/','/Game/Foundry/Scans/')):return
    filename=out/(hashlib.sha256(pack.encode()).hexdigest()[:10]+'-'+tex.get_name()+'.png')
    if filename.exists():raise RuntimeError('Ambiguous export target '+str(filename))
    try:
        task=u.AssetExportTask();task.set_editor_property('object',tex);task.set_editor_property('filename',str(filename));task.set_editor_property('automated',True);task.set_editor_property('prompt',False);task.set_editor_property('replace_identical',False)
        task.set_editor_property('exporter',u.TextureExporterPNG())
        ok=bool(u.Exporter.run_asset_export_task(task))
        if not ok or not filename.is_file():raise RuntimeError('Native exporter did not produce file')
        exports[pack]={'file':filename.name,'sha256':sha(filename),'bytes':filename.stat().st_size}
    except Exception as exc:exports[pack]={'unavailable':str(exc)}

rows={}
for pack,mat in sorted(materials.items()):
    check(pack);assert isinstance(mat,u.MaterialInstanceConstant),(pack,mat.get_class().get_name())
    parent=mat.get_editor_property('parent');row={'roles':sorted(owners[pack]),'parent':parent.get_path_name() if parent else None,
        'blend':str(lib.get_material_blend_mode(mat)) if hasattr(lib,'get_material_blend_mode') else str(mat.get_editor_property('base_property_overrides')),
        'scalar':{},'vector':{},'texture':{},'static_switch':{}}
    methods=(('scalar','get_scalar_parameter_names','get_material_instance_scalar_parameter_value'),
             ('vector','get_vector_parameter_names','get_material_instance_vector_parameter_value'),
             ('texture','get_texture_parameter_names','get_material_instance_texture_parameter_value'),
             ('static_switch','get_static_switch_parameter_names','get_material_instance_static_switch_parameter_value'))
    for kind,names_fn,value_fn in methods:
        try:names=sorted(str(n) for n in getattr(lib,names_fn)(mat))
        except Exception as exc:errors.append([pack,kind,'enumeration',str(exc)]);continue
        for name in names:
            try:
                value=getattr(lib,value_fn)(mat,name)
                if kind=='texture':
                    info=texture_info(value);row[kind][name]=info
                    if export and info and info.get('srgb') and re.search(r'(albedo|base[ _]?color|diffuse)',name+' '+info['package'].rsplit('/',1)[-1],re.I):export_color(value,info)
                else:row[kind][name]=primitive(value)
            except Exception as exc:errors.append([pack,kind,name,str(exc)])
    rows[pack]=row
    u.log(f'LANTERN_PBR_MATERIAL package={pack} scalar={len(row["scalar"])} vector={len(row["vector"])} texture={len(row["texture"])} switch={len(row["static_switch"])}')
# Collection defaults influence all source foliage; do not change them until
# graph and effective material values establish what health/season means.
collection=u.load_asset('/Game/MSPresets/MS_Foliage_Material/MaterialParameterCollection/MPC_GlobalFoliageActor');assert isinstance(collection,u.MaterialParameterCollection)
check(collection.get_path_name().split('.')[0]);scalars={str(name):str(collection.get_scalar_parameter_default_value(name)) for name in collection.get_scalar_parameter_names()}
vectors={str(name):str(collection.get_vector_parameter_default_value(name)) for name in collection.get_vector_parameter_names()}
for p in inspected:check(p)
assert rp.read_bytes()==receipt_bytes,'Read-only PBR audit must not change stage receipt'
(out/'material-audit.json').write_text(json.dumps({'receipt_sha256':hashlib.sha256(receipt_bytes).hexdigest(),'materials':rows,
    'collection_scalar':scalars,'collection_vector':vectors,'exports':exports,'errors':errors,'private_source_packages_unchanged':True},indent=2))
u.log(f'LANTERN_PBR_AUDIT materials={len(rows)} unique_source_packages={len(inspected)} errors={len(errors)} exported={sum("file" in x for x in exports.values())}')
assert all(row['scalar'] and row['vector'] and row['texture'] for name,row in rows.items() if '/BlackAlder/' in name or 'Norway_Spruce' in name), 'Missing effective tree parameter audit; do not guess tint'

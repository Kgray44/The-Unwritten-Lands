"""Exclusive-slot private V3 ground author; never run against Reach or canonical.

The caller must acquire the native authoring slot and must not have a staged
private candidate in use. A byte-exact rollback of the two runtime packages
and receipt is retained outside Content before the first save.
"""
from pathlib import Path
import hashlib,json,os,re,shutil,sys,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r'D:\UnwrittenLands\Wildwood-Lantern-Hollow')
assert os.environ.get('UNWRITTEN_LANTERN_ECOLOGY_AUTHOR')=='1','Exclusive native author admission required'
assert not (root.parent/'lantern-private-installed.json').exists(),'Private package lease still active'
sys.path.insert(0,str(root/'Tools/Verdant/Lantern'))
from GroundTreatment import SOURCE_MASTER,SOURCE_INSTANCE,SOURCE_HASHES,MASTER,INSTANCE,SOURCE_CODE_SHA,RUNTIME_CODE_SHA as V2_CODE_SHA,RELIEF_CM
from GroundVibrancy import derive_living,apply_living
V3_CODE_SHA='e16f04aa8516e210f36b254f067f20c3be66c8f2b8d408866153f63600f6ef50'
POLICY='habitat_litter_scan_composite_v3'
lib=u.MaterialEditingLibrary;assets=u.EditorAssetLibrary;P=u.MaterialProperty
stage=root/'Saved/LanternPrivate';rp=stage/'receipt.json';receipt=json.loads(rp.read_text());rows={r['package']:r for r in receipt['files']}
file=lambda p:root/'Content'/Path(p.removeprefix('/Game/')+'.uasset')
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
ground=receipt['runtime_ground_derivation']
assert ground['runtime_code_sha256']==V2_CODE_SHA and ground['source_code_sha256']==SOURCE_CODE_SHA
for pack,value in SOURCE_HASHES.items():assert sha(file(pack))==value,('Source changed',pack)
for pack in (MASTER,INSTANCE):
    p=file(pack);row=rows[p.relative_to(root).as_posix()]
    assert sha(p)==row['sha256'] and p.stat().st_size==row['bytes'],('Prior reviewed V2 package changed',pack)
backup=stage/('EcologyRollback-'+sha(rp)[:16]);backup.mkdir(exist_ok=False)
for p in (rp,file(MASTER),file(INSTANCE)):
    shutil.copy2(p,backup/p.name);assert sha(p)==sha(backup/p.name)
(backup/'rollback.json').write_text(json.dumps({'source_receipt_sha256':sha(rp),'files':{p.name:{'destination':str(p),'sha256':sha(p)} for p in (rp,file(MASTER),file(INSTANCE))}},indent=2))
source=u.load_asset(SOURCE_MASTER);original=u.load_asset(SOURCE_INSTANCE)
master=u.load_asset(MASTER);mi=u.load_asset(INSTANCE)
assert isinstance(source,u.Material) and isinstance(master,u.Material) and master!=source
assert isinstance(mi,u.MaterialInstanceConstant) and isinstance(original,u.MaterialInstanceConstant)
assert original.get_editor_property('parent')==source and mi.get_editor_property('parent')==master
node=lib.get_material_property_input_node(source,P.MP_BASE_COLOR);new_node=lib.get_material_property_input_node(master,P.MP_BASE_COLOR)
assert isinstance(node,u.MaterialExpressionCustom) and isinstance(new_node,u.MaterialExpressionCustom) and node!=new_node
assert all(lib.get_material_property_input_node(master,p)==new_node for p in (P.MP_NORMAL,P.MP_ROUGHNESS,P.MP_AMBIENT_OCCLUSION))
code=node.get_editor_property('code');prior=new_node.get_editor_property('code');patched=derive_living(code)
assert hashlib.sha256(prior.encode()).hexdigest()==V2_CODE_SHA and apply_living(prior)==patched
assert hashlib.sha256(patched.encode()).hexdigest()==V3_CODE_SHA

def wires(material,expr):
    names=list(lib.get_material_expression_input_names(expr));linked=list(lib.get_inputs_for_material_expression(material,expr));outputs=list(lib.get_input_node_output_names_for_material_expression(expr))
    assert len(names)==len(linked)==len(outputs)
    return [(str(n),i.get_class().get_name() if i else None,str(o)) for n,i,o in zip(names,linked,outputs)],linked

original_wires,_=wires(source,node);prior_wires,_=wires(master,new_node)
assert prior_wires[:len(original_wires)]==original_wires
assert [(n,c) for n,c,_ in prior_wires[len(original_wires):]]==[('LanternGroundMix','MaterialExpressionScalarParameter'),('LanternReliefCm','MaterialExpressionScalarParameter'),('LanternCameraCm','MaterialExpressionCameraPositionWS')]

def overrides(mat):
    result={}
    for key in ('scalar_parameter_values','vector_parameter_values','texture_parameter_values','static_parameters','base_property_overrides','phys_material'):
        try:result[key]=re.sub(r' \(0x[0-9A-Fa-f]+\)','',str(mat.get_editor_property(key)))
        except Exception:pass
    return result

expected=overrides(original);assert overrides(mi)==expected
node_param=lib.create_material_expression(master,u.MaterialExpressionScalarParameter)
node_param.set_editor_property('parameter_name','LanternEcology');node_param.set_editor_property('default_value',1.)
lib.add_custom_input(new_node,'LanternEcology');assert lib.connect_material_expressions(node_param,'',new_node,'LanternEcology')
new_node.set_editor_property('code',patched)
actual_wires,linked=wires(master,new_node)
assert actual_wires[:-1]==prior_wires and actual_wires[-1][:2]==('LanternEcology','MaterialExpressionScalarParameter')
assert abs(linked[-1].get_editor_property('default_value')-1.)<.0001 and new_node.get_editor_property('code')==patched
try:errors=list(lib.recompile_material(master))
except RuntimeError as exc:
    if 'this editor has no renderer' not in str(exc):raise
    errors=[];u.log('LANTERN_GROUND_ECOLOGY native nullrhi; packaged compile mandatory')
assert not errors,errors
lib.update_material_instance(mi)
assert mi.get_editor_property('parent')==master and overrides(mi)==expected
assert abs(lib.get_material_instance_scalar_parameter_value(mi,'LanternEcology')-1.)<.0001
assert assets.save_loaded_asset(master,False) and assets.save_loaded_asset(mi,False)
registry=u.AssetRegistryHelpers.get_asset_registry();registry.scan_files_synchronous([str(file(MASTER)),str(file(INSTANCE))],True)
opts=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True,include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
work=[MASTER,INSTANCE];seen=set();missing=[]
while work:
    p=work.pop()
    if p in seen:continue
    seen.add(p)
    for value in registry.get_dependencies(u.Name(p),opts) or []:
        dep=str(value)
        if dep.startswith('/Script/'):continue
        assert not dep.startswith('/ProceduralVegetationEditor/'),('Editor-only dependency',dep)
        if not assets.does_asset_exist(dep) and not u.load_asset(dep):missing.append((p,dep))
        if dep.startswith('/Game/'):work.append(dep)
assert not missing,missing
for p,value in SOURCE_HASHES.items():assert sha(file(p))==value
assert node.get_editor_property('code')==code and original.get_editor_property('parent')==source and overrides(original)==expected
for pack in (MASTER,INSTANCE):
    p=file(pack);row=rows[p.relative_to(root).as_posix()];row['bytes']=p.stat().st_size;row['sha256']=sha(p)
receipt['bytes']=sum(row['bytes'] for row in rows.values());receipt['files']=list(rows.values())
ground.update(runtime_code_sha256=V3_CODE_SHA,dependency_packages_checked=len(seen),missing_dependencies=missing,
    new_input_bindings={n:c for n,c,_ in actual_wires[len(original_wires):]},ecology_policy=POLICY,ecology_default=1.,
    prior_runtime_code_sha256=V2_CODE_SHA,minimum_scan_share=.42,actual_source_channels=['color','normal','roughness','occlusion'])
assert ground['new_input_bindings']['LanternEcology']=='MaterialExpressionScalarParameter'
pending=rp.with_suffix('.pending');assert not pending.exists();pending.write_text(json.dumps(receipt,indent=2));pending.replace(rp)
u.log(f'LANTERN_GROUND_ECOLOGY_AUTHOR policy={POLICY} source_unchanged=1 prior={V2_CODE_SHA} actual={V3_CODE_SHA} rollback={backup.name}')

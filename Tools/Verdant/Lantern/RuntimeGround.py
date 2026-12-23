"""Native isolated-D ground derivation only, original stock material unchanged."""
from pathlib import Path
import hashlib,json,re,sys,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=='D:' and root.name=='Wildwood-Lantern-Hollow'
sys.path.insert(0,str(root/'Tools/Verdant/Lantern'))
from GroundTreatment import SOURCE_MASTER,SOURCE_INSTANCE,SOURCE_HASHES,ROOT,MASTER,INSTANCE,derive,derive_v1,SOURCE_CODE_SHA,RUNTIME_CODE_SHA,RELIEF_CM,PARALLAX_STEPS
lib=u.MaterialEditingLibrary;assets=u.EditorAssetLibrary;tools=u.AssetToolsHelpers.get_asset_tools();P=u.MaterialProperty
stage=root/'Saved/LanternPrivate';rp=stage/'receipt.json';receipt=json.loads(rp.read_text());rows={r['package']:r for r in receipt['files']}
file=lambda pack:root/'Content'/Path(pack.removeprefix('/Game/')+'.uasset')
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
for package,expected in SOURCE_HASHES.items():assert sha(file(package))==expected,('Unreviewed stock graph',package)
source=u.load_asset(SOURCE_MASTER);original=u.load_asset(SOURCE_INSTANCE)
assert isinstance(source,u.Material) and isinstance(original,u.MaterialInstanceConstant) and original.get_editor_property('parent')==source
node=lib.get_material_property_input_node(source,P.MP_BASE_COLOR)
assert isinstance(node,u.MaterialExpressionCustom) and all(lib.get_material_property_input_node(source,p)==node for p in (P.MP_NORMAL,P.MP_ROUGHNESS,P.MP_AMBIENT_OCCLUSION))
code=node.get_editor_property('code');assert hashlib.sha256(code.encode()).hexdigest()==SOURCE_CODE_SHA,'Unreviewed native source shader'
patched=derive(code);assert hashlib.sha256(patched.encode()).hexdigest()==RUNTIME_CODE_SHA
new=u.load_asset(MASTER) if assets.does_asset_exist(MASTER) else tools.duplicate_asset(MASTER.split('/')[-1],ROOT,source)
assert isinstance(new,u.Material) and new!=source
new_node=lib.get_material_property_input_node(new,P.MP_BASE_COLOR)
assert new_node!=node and all(lib.get_material_property_input_node(new,p)==new_node for p in (P.MP_NORMAL,P.MP_ROUGHNESS,P.MP_AMBIENT_OCCLUSION))
if new_node.get_editor_property('code')!=patched:
    prior=new_node.get_editor_property('code')
    assert prior in (code,derive_v1(code)),'Unexpected prior private shader'
    def pin(name,cls,**kwargs):
        param=lib.create_material_expression(new,cls)
        for k,v in kwargs.items():param.set_editor_property(k,v)
        lib.add_custom_input(new_node,name);assert lib.connect_material_expressions(param,'',new_node,name)
    if prior==code:pin('LanternGroundMix',u.MaterialExpressionScalarParameter,parameter_name='LanternGroundMix',default_value=1.)
    pin('LanternReliefCm',u.MaterialExpressionScalarParameter,parameter_name='LanternReliefCm',default_value=RELIEF_CM)
    pin('LanternCameraCm',u.MaterialExpressionCameraPositionWS)
    new_node.set_editor_property('code',patched)
assert new_node.get_editor_property('code')==patched
# Verify actual custom expression wires, not merely the code string.
def wires(material,expr):
    names=list(lib.get_material_expression_input_names(expr))
    linked=list(lib.get_inputs_for_material_expression(material,expr))
    outputs=list(lib.get_input_node_output_names_for_material_expression(expr))
    assert len(names)==len(linked)==len(outputs)
    return [(str(n),i.get_class().get_name() if i else None,str(o)) for n,i,o in zip(names,linked,outputs)],linked
source_wires,_=wires(source,node); runtime_wires,linked=wires(new,new_node)
assert runtime_wires[:len(source_wires)]==source_wires,'Existing stock custom input wiring changed'
extra=runtime_wires[len(source_wires):]
assert [(n,c) for n,c,_ in extra]==[('LanternGroundMix','MaterialExpressionScalarParameter'),('LanternReliefCm','MaterialExpressionScalarParameter'),('LanternCameraCm','MaterialExpressionCameraPositionWS')],extra
assert abs(linked[-3].get_editor_property('default_value')-1.)<.0001 and abs(linked[-2].get_editor_property('default_value')-RELIEF_CM)<.0001
# Native renderer compile where available; NullRHI authoring is provisional
# and requires actual later packaged shader and screenshot validation.
try:errors=list(lib.recompile_material(new))
except RuntimeError as exc:
    if 'this editor has no renderer' not in str(exc):raise
    errors=[];u.log('LANTERN_GROUND_NATIVE nullrhi; cook compile mandatory')
assert not errors,errors
assert assets.save_loaded_asset(new,False)
mi=u.load_asset(INSTANCE) if assets.does_asset_exist(INSTANCE) else tools.duplicate_asset(INSTANCE.split('/')[-1],ROOT,original)
assert isinstance(mi,u.MaterialInstanceConstant) and mi!=original

def overrides(m):
    result={}
    for key in ('scalar_parameter_values','vector_parameter_values','texture_parameter_values','static_parameters','base_property_overrides','phys_material'):
        try:result[key]=re.sub(r" \(0x[0-9A-Fa-f]+\)","",str(m.get_editor_property(key)))
        except Exception:pass
    return result
expected=overrides(original);actual=overrides(mi)
assert actual==expected,('Private MI original override mismatch',[(k,expected.get(k),actual.get(k)) for k in set(expected)|set(actual) if expected.get(k)!=actual.get(k)])
lib.set_material_instance_parent(mi,new);lib.update_material_instance(mi)
assert mi.get_editor_property('parent')==new and overrides(mi)==overrides(original)
assert assets.save_loaded_asset(mi,False)
assert node.get_editor_property('code')==code and original.get_editor_property('parent')==source
# Persisted registry proof on both exact copied packages. Native cook remains
# mandatory for shader compilation, but stale or editor-only paths are refused.
registry=u.AssetRegistryHelpers.get_asset_registry()
registry.scan_files_synchronous([str(file(MASTER)),str(file(INSTANCE))],True)
opts=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True,include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
work=[MASTER,INSTANCE];seen=set();missing=[]
while work:
    pack=work.pop()
    if pack in seen:continue
    seen.add(pack)
    for value in registry.get_dependencies(u.Name(pack),opts) or []:
        dep=str(value)
        if dep.startswith('/Script/'):continue
        assert not dep.startswith('/ProceduralVegetationEditor/'),('Editor-only dependency in ground graph',dep)
        if not assets.does_asset_exist(dep) and not u.load_asset(dep):missing.append((pack,dep))
        if dep.startswith('/Game/'):work.append(dep)
assert not missing,missing
for package,expected in SOURCE_HASHES.items():assert sha(file(package))==expected,('Source disk changed',package)
for a,b in ((SOURCE_MASTER,MASTER),(SOURCE_INSTANCE,INSTANCE)):
    orig,out=file(a),file(b);rel=out.relative_to(root).as_posix()
    rows[rel]={'package':rel,'bytes':out.stat().st_size,'sha256':sha(out),'source_sha256':sha(orig),'source_bytes':orig.stat().st_size,'derived':True,'derivation':'Exact copied private comparison ground shader with native scan microrelief; semantic/physical overrides unchanged'}
receipt['files']=list(rows.values());receipt['bytes']=sum(x['bytes'] for x in rows.values())
receipt['runtime_ground_derivation']={'source_master':SOURCE_MASTER,'source_instance':SOURCE_INSTANCE,'runtime_master':MASTER,'runtime_instance':INSTANCE,'source_code_sha256':hashlib.sha256(code.encode()).hexdigest(),'runtime_code_sha256':hashlib.sha256(patched.encode()).hexdigest(),'semantic_overrides_preserved':True,'source_packages_unchanged':True,'dependency_packages_checked':len(seen),'missing_dependencies':missing,'microrelief_cm':RELIEF_CM,'parallax_steps':PARALLAX_STEPS,'height_channel':'VaORHMap.B','actual_normal':'VaNormalMap','original_custom_wires_preserved':True,'new_input_bindings':{n:c for n,c,_ in extra}}
tmp=rp.with_suffix('.pending');tmp.write_text(json.dumps(receipt,indent=2));tmp.replace(rp)
u.log('LANTERN_GROUND_DERIVATION exact source unchanged, copied materials=2')

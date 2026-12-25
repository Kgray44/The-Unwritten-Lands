"""Read exact current private MegaPlant MPC defaults in already-audited stage.
No package modification, world change, material author, or rendered claim.
"""
from pathlib import Path
import hashlib,json,math,os,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r'D:\UnwrittenLands\WildwoodStudioSurfaceReadbackAudit')
assert os.environ.get('UNWRITTEN_STUDIO_SURFACE_SEASON_AUDIT')=='1'
folder=root/'Saved/StudioSurfaceReadback';outfile=folder/'actual-season-defaults.json';assert not outfile.exists()
def sha(path):
    with path.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
immutable={'actual-materials.json':'37b85941a2cdc45c2133f7341951d6b9da0c454fe3497c1f3d00774f02016947','admission.json':'7108f08507b3ca5f39414a8712d0523231a248a97fe178641876319406e8c0ab','studio-clone-content.json':'f09af98d1fc6599c4c471d71743e5df2b9775708fe2f21f51dd9a5e255668bd8'}
for rel,h in immutable.items():assert sha(folder/rel)==h,rel
prior=json.loads((folder/'actual-materials.json').read_bytes());assert prior['status']=='MEASURED_READ_ONLY_CURRENT_SURFACE_MATERIALS' and prior['source_unchanged'] is True
ledger={x['path']:x for x in json.loads((folder/'studio-clone-content.json').read_bytes())['files']}
base='/Game/Megaplant_Library/RuntimeMaterials/SampleAssets/Materials/MaterialFunctions/'
paths={'MPC_GlobalFoliageActor':'65ba79fcd182d4f8df097019751c407b0fd4467a179fa641c4f564a70de118ba','MF_HealthSeason':'0536539616e347133fc39281d1a71ac71459bf69174f7a2f09b5ca35472941c1'}
def packages():
    for name,h in paths.items():
        rel='Content/'+(base+name).removeprefix('/Game/')+'.uasset';p=root/rel
        assert p.resolve()==p and p.stat().st_size==ledger[rel]['bytes'] and sha(p)==h==ledger[rel]['sha256'],rel
packages()
collection=u.load_asset(base+'MPC_GlobalFoliageActor');assert isinstance(collection,u.MaterialParameterCollection)
assert collection.get_path_name().split('.')[0]==base+'MPC_GlobalFoliageActor'
scalars={str(x):float(collection.get_scalar_parameter_default_value(x)) for x in collection.get_scalar_parameter_names()}
assert {'Health','Season Strength'}<=scalars.keys() and all(math.isfinite(x) for x in scalars.values())
func=u.load_asset(base+'MF_HealthSeason');assert isinstance(func,u.MaterialFunction);lib=u.MaterialEditingLibrary
nodes=list(lib.get_material_function_expressions(func));byname={n.get_name():i for i,n in enumerate(nodes)};assert len(byname)==len(nodes)
graph=[]
for n in nodes:
    properties={}
    for name in ('parameter_name','default_value','input_name','output_name','collection','material_function','desc','const_a','const_b','const_alpha'):
        try:v=n.get_editor_property(name)
        except Exception:continue
        if isinstance(v,u.Object):v=v.get_path_name().split('.')[0]
        elif isinstance(v,u.LinearColor):v=[v.r,v.g,v.b,v.a]
        elif not isinstance(v,(int,float,bool,str)):v=str(v)
        properties[name]=v
    names=list(lib.get_material_expression_input_names(n));links=list(lib.get_inputs_for_material_function_expression(func,n));outs=list(lib.get_input_node_output_names_for_material_expression(n));assert len(names)==len(links)==len(outs)
    graph.append({'class':n.get_class().get_name(),'properties':properties,'links':[(str(k),byname[v.get_name()] if v else None,str(o)) for k,v,o in zip(names,links,outs)]})
actual_seasons=[n for n in graph if n['class']=='MaterialExpressionStaticSwitchParameter' and n['properties'].get('parameter_name')=='Seasons'];assert len(actual_seasons)==1
actual_collection={n['properties'].get('parameter_name') for n in graph if n['class']=='MaterialExpressionCollectionParameter' and n['properties'].get('collection')==base+'MPC_GlobalFoliageActor'};assert {'Health','Season Strength'}<=actual_collection
packages()
for rel,h in immutable.items():assert sha(folder/rel)==h
result={'status':'MEASURED_CURRENT_MEGAPLANT_DEFAULT_SEASON','same_prior_material_audit_sha256':immutable['actual-materials.json'],'collection':base+'MPC_GlobalFoliageActor','default_scalars':scalars,'health_season_graph':graph,'source_package_sha256':paths,'source_unchanged':True,'live_world_values_qualified':False,'rendered_pixel_qualified':False,'release_eligible':False,'publication_authority':False}
with outfile.open('x',encoding='utf8') as stream:json.dump(result,stream,indent=2)
u.log('STUDIO_SURFACE_SEASON_DEFAULTS COMPLETE actual_defaults=1 live_world_values=0 source_unchanged=1')

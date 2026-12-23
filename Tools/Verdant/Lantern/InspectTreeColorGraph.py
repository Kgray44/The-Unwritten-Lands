"""Read-only native graph evidence for the actual rooted spruce/Alder PBR tint paths.
No recolor or material save; exact source packages hashed before and after.
"""
from pathlib import Path
import hashlib,json,os,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r'D:\UnwrittenLands\Wildwood-Lantern-Hollow')
assert os.environ.get('UNWRITTEN_LANTERN_ECOLOGY_AUTHOR')=='1'
assert not (root.parent/'lantern-private-installed.json').exists()
stage=root/'Saved/LanternPrivate';rp=stage/'receipt.json';before=rp.read_bytes();receipt=json.loads(before)
rows={x['package']:x for x in receipt['files']}
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
lib=u.MaterialEditingLibrary;checked=set();graphs={};chain={}
def package(o):return o.get_path_name().split('.',1)[0]
def check(o):
    p=package(o)
    if p.startswith('/Game/'):
        f=root/'Content'/(p.removeprefix('/Game/')+'.uasset')
        r=rows[f.relative_to(root).as_posix()]
        assert f.stat().st_size==r['bytes'] and sha(f)==r['sha256'],p
        checked.add(p)
    return p

def clean(value):
    if isinstance(value,u.LinearColor):return [value.r,value.g,value.b,value.a]
    if isinstance(value,(int,float,bool,str)):return value
    if isinstance(value,u.Object):return package(value)
    return str(value)

def selected(node):
    d={}
    for key in ('parameter_name','default_value','input_name','output_name','input_type','desc','const_a','const_b','const_alpha','r','g','b','a','sampler_type','texture','material_function','collection','code','output_type'):
        try:
            raw=node.get_editor_property(key)
            # Private graph provenance and shader semantics only, no asset export.
            if key=='code' and isinstance(raw,str):d[key]=raw
            else:d[key]=clean(raw)
        except Exception:pass
    return d

def graph(o):
    p=check(o)
    if p in graphs:return
    if isinstance(o,u.Material):
        nodes=list(lib.get_material_expressions(o))
        source=lambda n:lib.get_inputs_for_material_expression(o,n)
    elif isinstance(o,u.MaterialFunction):
        nodes=list(lib.get_material_function_expressions(o))
        source=lambda n:lib.get_inputs_for_material_function_expression(o,n)
    else:raise RuntimeError(('Unsupported native graph',p,o.get_class().get_name()))
    indices={n.get_name():i for i,n in enumerate(nodes)}
    assert len(indices)==len(nodes)
    out={'class':o.get_class().get_name(),'nodes':[],'material_outputs':{}}
    graphs[p]=out
    for node in nodes:
        n=list(lib.get_material_expression_input_names(node));l=list(source(node));q=list(lib.get_input_node_output_names_for_material_expression(node))
        assert len(n)==len(l)==len(q),(p,node.get_name())
        entry={'class':node.get_class().get_name(),'name':node.get_name(),'properties':selected(node),
            'inputs':[(str(k),indices[v.get_name()] if v else None,str(s)) for k,v,s in zip(n,l,q)]}
        out['nodes'].append(entry)
        if isinstance(node,u.MaterialExpressionMaterialFunctionCall):
            f=node.get_editor_property('material_function')
            if f and package(f).startswith('/Game/'):graph(f)
    if isinstance(o,u.Material):
        for n in ('MP_MATERIAL_ATTRIBUTES','MP_BASE_COLOR','MP_SPECULAR','MP_ROUGHNESS','MP_AMBIENT_OCCLUSION','MP_OPACITY','MP_OPACITY_MASK','MP_SUBSURFACE_COLOR'):
            prop=getattr(u.MaterialProperty,n,None)
            if prop is None:continue
            v=lib.get_material_property_input_node(o,prop)
            if v:out['material_outputs'][n]=[indices[v.get_name()],str(lib.get_material_property_input_node_output_name(o,prop))]
    u.log(f'LANTERN_COLOR_GRAPH package={p} nodes={len(nodes)}')

for p in ('/Game/Megaplant_Library/Tree_Norway_Spruce/Materials/MI_Norway_Spruce_Foliage_01',
          '/Game/Megaplant_Library/Tree_Norway_Spruce/Materials/MI_Norway_Spruce_Bark_01',
          '/Game/BlackAlder/RuntimeWind/MI_BlackAlder_TwoSided',
          '/Game/BlackAlder/RuntimeWind/MI_BlackAlder_Trunk_01'):
    m=u.load_asset(p);parents=[]
    while isinstance(m,u.MaterialInstanceConstant):
        parents.append(check(m));m=m.get_editor_property('parent');assert m
    assert isinstance(m,u.Material);parents.append(check(m));chain[p]=parents;graph(m)
for p in checked:check(u.load_asset(p))
assert rp.read_bytes()==before
dst=stage/('TreeColorGraph-'+hashlib.sha256(before).hexdigest()[:16]+'.json');assert not dst.exists()
dst.write_text(json.dumps({'receipt_sha256':hashlib.sha256(before).hexdigest(),'chains':chain,'graphs':graphs,'packages':sorted(checked)},indent=2))
u.log(f'LANTERN_COLOR_GRAPH_AUDIT graphs={len(graphs)} packages={len(checked)} exact_source_unchanged=1')

"""Derive a bank-aware soil from the existing strand. UV1 is local to the fine mesh."""

SEDIMENT = """
// Blend from floodplain into exposed silt, water-darkened margins and
// gravel bars. Disrupt the boundary at shorter scales than the mesh.
float gravel = smoothstep(.01,.97,BankUV.x + BankUV.x*(1.-BankUV.x)*(.97*field.y+1.44*field.z+.71*field.w));
float soak = smoothstep(.01,.98,BankUV.y);
[branch] if (gravel>0.)
{
    float bar = smoothstep(-.32,.23,field.y+.58*field.z-.27*field.x);
    float3 clay = lerp(float3(.067,.042,.026),float3(.221,.135,.073),bar);
    float3 slate = lerp(float3(.064,.066,.059),float3(.218,.187,.135),saturate(.56+1.3*field.w+.52*field.z));
    float3 sediment = lerp(clay,slate,saturate(.24+.53*soak+.38*field.y));
    base = lerp(base,sediment,gravel);
    shade = lerp(shade,clamp(.90+.47*grain-.37*soak,.32,1.27),gravel);
    rough = lerp(rough,.82-.42*soak+.12*field.w,gravel);
    turf *= 1.-gravel;
    relief = lerp(relief,1.44,gravel);
}
"""


def riverbed(code):
    def swap(token, replacement):
        nonlocal code
        assert code.count(token)==1,token
        code=code.replace(token,replacement)
    swap("// Two independent scatters",SEDIMENT+"// Two independent scatters")
    swap("float mask = loose*visibility*fade*lerp(scatter,density*step(.21,h.z),sandMask);",
         """float shingle = smoothstep(.05,.56,h.z+.38*field.z+.33*soak);
        float mask = loose*visibility*fade*lerp(lerp(scatter,density*step(.21,h.z),sandMask),shingle,gravel);""")
    swap("base = lerp(base,lerp(pebble,sprig,blade),mark);",
         """pebble = lerp(pebble,pebble*lerp(float3(.63,.66,.72),float3(1.11,.95,.78),h.z),gravel);
        base = lerp(base,lerp(pebble,sprig,blade),mark);""")
    return code


def create():
    import unreal as u
    from CoastMaterials import MEL,ROOT
    from Spindrift import assets, tools, finish
    get=lambda name: assets.load_asset(ROOT+"/"+name)
    if assets.does_asset_exist(ROOT+"/MI_Riverbed"):
        instance=get("MI_Riverbed")
        assert instance.get_editor_property("parent")==get("M_Riverbed")
        return instance
    src=get("M_Afterwash")
    old=get("MI_Afterwash")
    assert old.get_editor_property("parent")==src
    prop=u.MaterialProperty.MP_BASE_COLOR
    original=MEL.get_material_property_input_node(src,prop)
    code=riverbed(original.get_editor_property("code"))
    assert not assets.does_asset_exist(ROOT+"/M_Riverbed")
    master=tools.duplicate_asset("M_Riverbed",ROOT,src)
    node=MEL.get_material_property_input_node(master,prop)
    assert master!=src and node!=original
    channel=MEL.create_material_expression(master,u.MaterialExpressionTextureCoordinate)
    channel.set_editor_property("coordinate_index",1)
    MEL.add_custom_input(node,"BankUV")
    assert MEL.connect_material_expressions(channel,"",node,"BankUV")
    node.set_editor_property("code",code)
    finish(master)
    instance=tools.duplicate_asset("MI_Riverbed",ROOT,old)
    assert instance and instance!=old
    MEL.set_material_instance_parent(instance,master)
    MEL.update_material_instance(instance)
    assert assets.save_loaded_asset(instance,False)
    return instance

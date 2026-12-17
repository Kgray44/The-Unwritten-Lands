"""Create an editable Single Layer Water variant, preserving MI_ShoreDetail."""
from pathlib import Path


def motion():
    source = Path(__file__).resolve().parents[1] / "Source/UnwrittenLands/CoastSwash.h"
    expression = source.read_text().split("// SWASH_BEGIN",1)[1].split("// SWASH_END",1)[0]
    expression = expression.replace("const double ", "float ").replace("Ramp(", "smoothstep(")
    expression = expression.replace("return strength", "swashZ = strength")
    return """
float signedDepth=BeachUV.x;
float swashZ=0.;
[branch] if (signedDepth>-2.8 && signedDepth<3.9)
{
    float x=p.x,y=p.y,d=signedDepth;
    float strength=clamp(SwellGain,0.,2.)*saturate(SwashReach);
""" + expression + """
}
"""


def transform(code, pixel):
    code = code.replace("\r\n","\n")
    def inject(old, new):
        nonlocal code
        if code.count(old)!=1:
            raise ValueError("Check the installed shoreline near "+old)
        code=code.replace(old,new)
    inject("smoothstep(0.,4.,depthM)", "smoothstep(0.,4.,BeachUV.x)")
    if not pixel:
        inject("return 100.*scale*float3(q*travel,raw*limitHeight);",
               motion()+"return 100.*float3(scale*q*travel,scale*raw*limitHeight+swashZ);")
        return code
    inject("float reach = max(0.01, FoamReachM);","""
// Measure the interpolated vertex displacement rather than repeating the
// wave trains per pixel. The bottom follows the same terrain triangles.
depthM=max(0.,BeachUV.x+.01*(DisplacedCm.z-PositionCm.z));
float reach = max(0.01, FoamReachM);""")
    inject("float foam = saturate(FoamStrength*", """
float swashLace=1.-smoothstep(.014,.094+min(.12,fwidth(depthM)),
    abs(depthM-.070-.063*(patches.y-patches.z)));
shoreFoam+=swashLace*(.19+.59*froth)*saturate(SwellGain*SwashReach);
float foam = saturate(FoamStrength*""")
    inject("WakeGain*fringe);",
           "WakeGain*fringe*(1.-.41*smoothstep(.45,1.2,depthM))*(1.-.55*scour));")
    return code


def create_swash():
    import unreal as u
    from CoastMaterials import MEL, ROOT
    from Spindrift import assets, tools, finish
    if assets.does_asset_exist(ROOT+"/MI_Swash"):
        return assets.load_asset(ROOT+"/MI_Swash")
    source=assets.load_asset(ROOT+"/M_ShoreDetail")
    prior=assets.load_asset(ROOT+"/MI_ShoreDetail")
    assert source and prior and not assets.does_asset_exist(ROOT+"/M_Swash")
    graphs=[]
    for prop,pixel in ((u.MaterialProperty.MP_BASE_COLOR,True),
                       (u.MaterialProperty.MP_WORLD_POSITION_OFFSET,False)):
        old=MEL.get_material_property_input_node(source,prop)
        assert isinstance(old,u.MaterialExpressionCustom)
        graphs.append((prop,old,transform(old.get_editor_property("code"),pixel)))
    master=tools.duplicate_asset("M_Swash",ROOT,source)
    assert master and master!=source
    uv=MEL.create_material_expression(master,u.MaterialExpressionTextureCoordinate,-1210,1140)
    uv.set_editor_property("coordinate_index",1)
    gain=MEL.create_material_expression(master,u.MaterialExpressionScalarParameter,-1210,1270)
    gain.set_editor_property("parameter_name","SwashReach")
    gain.set_editor_property("group","Shore")
    gain.set_editor_property("default_value",1.)
    for prop,old,code in graphs:
        node=MEL.get_material_property_input_node(master,prop)
        assert node and node!=old
        for link,name in ((uv,"BeachUV"),(gain,"SwashReach")):
            MEL.add_custom_input(node,name)
            assert MEL.connect_material_expressions(link,"",node,name)
        if prop==u.MaterialProperty.MP_BASE_COLOR:
            displaced=MEL.create_material_expression(master,u.MaterialExpressionWorldPosition,-1210,1390)
            MEL.add_custom_input(node,"DisplacedCm")
            assert MEL.connect_material_expressions(displaced,"",node,"DisplacedCm")
        node.set_editor_property("code",code)
    finish(master)
    instance=tools.duplicate_asset("MI_Swash",ROOT,prior)
    assert instance and instance!=prior
    MEL.set_material_instance_parent(instance,master)
    MEL.update_material_instance(instance)
    assert assets.save_loaded_asset(instance,False)
    return instance

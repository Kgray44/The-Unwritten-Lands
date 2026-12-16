"""Native storm response. Create new masters, never replace authored materials."""
import unreal as u
from CoastMaterials import MEL, ROOT

assets=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()


def finish(material):
    MEL.layout_material_expressions(material)
    errors=MEL.recompile_material(material)
    if errors or not assets.save_loaded_asset(material,False):
        raise RuntimeError(f"Cannot save {material}: {errors}")
    return material


def create_spray():
    name="M_Spindrift"
    path=ROOT+"/"+name
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    m=tools.create_asset(name,ROOT,u.Material,u.MaterialFactoryNew())
    m.set_editor_property("blend_mode",u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided",True)
    shade=MEL.create_material_expression(m,u.MaterialExpressionCustom)
    shade.set_editor_property("description","Airborne sea water")
    shade.set_editor_property("code","""
float2 p = Tex*2.0-1.0;
float feather = saturate(1.0-dot(p,p));
float splinter = sin(p.x*17.+sin(p.y*7.))*sin(p.y*13.-p.x*4.);
Alpha = saturate(Density*feather*feather*(1.0+.34*splinter)*Visibility);
return Color.rgb*Brightness;
""")
    params=[]
    for key,default in (("Brightness",2.4),("Visibility",1.)):
        param=MEL.create_material_expression(m,u.MaterialExpressionScalarParameter)
        param.set_editor_property("parameter_name",key)
        param.set_editor_property("default_value",default)
        params.append((key,param,""))
    colors=MEL.create_material_expression(m,u.MaterialExpressionVertexColor)
    params.extend([("Tex",MEL.create_material_expression(m,u.MaterialExpressionTextureCoordinate),""),
                   ("Density",colors,"A"),("Color",colors,"")])
    for pin,node,out in params:
        MEL.add_custom_input(shade,pin)
        assert MEL.connect_material_expressions(node,out,shade,pin)
    MEL.add_custom_output(shade,"Alpha",u.CustomMaterialOutputType.CMOT_FLOAT1)
    assert MEL.connect_material_property(shade,"",u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert MEL.connect_material_property(shade,"Alpha",u.MaterialProperty.MP_OPACITY)
    return finish(m)


def create_breakers():
    name="M_BreakingSea"
    path=ROOT+"/"+name
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    original=assets.load_asset(ROOT+"/M_WaterSurface")
    prop=u.MaterialProperty.MP_BASE_COLOR
    previous=MEL.get_material_property_input_node(original,prop)
    code=previous.get_editor_property("code")
    edits=(
        ("float2 swellSlope = slope;", """float2 swellSlope = slope;
float gale = smoothstep(5.0,19.0,speed) * saturate(GaleResponse);
force *= 1.0 + gale*.53;
"""),
        ("float lift = (0.72 + 0.56*cap)", "float lift = (0.72 + 0.56*cap + 1.6*gale)"),
        ("float foam = saturate(FoamStrength", """// Breaking crests with streaks that travel downwind. Keep step rings independent.
float crestFace = smoothstep(.014,.108,1.-det);
float strand = sin(uv.y*3.2 + .66*sin(uv.x*.79-t*2.4) + patches.y*3.0);
float streak = smoothstep(.11,.86,strand)*smoothstep(.20,.69,field);
float torn = saturate(.18 + .78*lace + .54*streak + .23*(patches.z-.5));
offshoreFoam += gale*crestFace*torn*smoothstep(.4,1.8,depthM);
shoreFoam += gale*.46*wash*torn;
float foam = saturate(FoamStrength"""))
    for token,replacement in edits:
        if code.count(token)!=1:
            raise RuntimeError("Review edited water input "+token)
        code=code.replace(token,replacement)
    m=tools.duplicate_asset(name,ROOT,original)
    assert m and m!=original
    custom=MEL.get_material_property_input_node(m,prop)
    assert custom and custom!=previous
    param=MEL.create_material_expression(m,u.MaterialExpressionScalarParameter)
    param.set_editor_property("parameter_name","GaleResponse")
    param.set_editor_property("default_value",1.)
    MEL.add_custom_input(custom,"GaleResponse")
    assert MEL.connect_material_expressions(param,"",custom,"GaleResponse")
    custom.set_editor_property("code",code)
    return finish(m)


def create_sea():
    name="MI_BreakingSea"
    path=ROOT+"/"+name
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    master=create_breakers()
    original=assets.load_asset(ROOT+"/MI_GoldenCoast")
    instance=tools.duplicate_asset(name,ROOT,original)
    assert instance and instance!=original
    MEL.set_material_instance_parent(instance,master)
    MEL.update_material_instance(instance)
    assert assets.save_loaded_asset(instance,False)
    return instance

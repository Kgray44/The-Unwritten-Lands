"""Soften the creek reflection under the same local rain that drives impacts."""
from Glints import glints
from DriftingWake import candidate
from Estuary import displacement, shade
from RillMaterial import surface_code
from Streamers import streamers


def storm(source,rings):
    source=source.replace("\r","")
    base=streamers(candidate(shade(surface_code(rings)),rings),rings)
    marker="float rain = saturate(RainIntensity);"
    if source!=glints(base,rings) or source.count(marker)!=1:
        raise ValueError("Review changed creek material before adjusting wet reflections")
    return source.replace(marker,marker+"\nStormSpecular = DrySpecular*(1.-saturate(RainScatter)*rain);")


def create():
    import unreal as u
    from CoastMaterials import ROOT,MEL
    from Spindrift import assets,tools,finish
    from Wash import RINGS
    colour=u.MaterialProperty.MP_BASE_COLOR
    offset=u.MaterialProperty.MP_WORLD_POSITION_OFFSET
    specular=u.MaterialProperty.MP_SPECULAR
    node=lambda m,p:MEL.get_material_property_input_node(m,p)
    read=lambda m,p:node(m,p).get_editor_property("code").replace("\r","")
    base=assets.load_asset(ROOT+"/M_CreekGlints")
    assert read(base,offset)==displacement()
    name="M_CreekStorm"
    code=storm(read(base,colour),RINGS)
    if assets.does_asset_exist(ROOT+"/"+name):
        trial=assets.load_asset(ROOT+"/"+name)
        assert read(trial,colour)==code and read(trial,offset)==displacement()
        assert node(trial,specular)==node(trial,colour)
        return trial
    trial=tools.duplicate_asset(name,ROOT,base)
    assert trial and trial!=base
    value=node(trial,colour)
    assert value!=node(base,colour)
    dry=node(trial,specular)
    assert str(dry.get_editor_property("parameter_name"))=="WaterSpecular"
    scatter=MEL.create_material_expression(trial,u.MaterialExpressionScalarParameter)
    scatter.set_editor_property("parameter_name","RainScatter")
    scatter.set_editor_property("group","Creek")
    scatter.set_editor_property("default_value",.42)
    for pin,source in (("DrySpecular",dry),("RainScatter",scatter)):
        MEL.add_custom_input(value,pin)
        assert MEL.connect_material_expressions(source,"",value,pin)
    MEL.add_custom_output(value,"StormSpecular",u.CustomMaterialOutputType.CMOT_FLOAT1)
    value.set_editor_property("code",code)
    assert MEL.connect_material_property(value,"StormSpecular",specular)
    return finish(trial)

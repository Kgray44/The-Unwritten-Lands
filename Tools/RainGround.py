"""Derive native rain response from Windward's authored dune floor, once."""
import unreal as ue
from CoastMaterials import MEL, ROOT

WET = """
// Share the original filtered grain fields. Moisture collects in low
// pockets first and is still visible there after the edges dry.
float reservoir = saturate(GroundWetness);
float basin = saturate(.5 - .83*field.x - .59*field.y + .27*ridge);
float absorption = saturate(reservoir*(.74 + .56*basin + .28*humus));
float exposed = (1.-damp)*absorption;
float film = smoothstep(.34,.96,absorption + .14*basin);
float sheen = film*(1.-damp)*lerp(1.,.36,turf);
shade *= 1.-exposed*saturate(WetDarkening)*lerp(1.,.63,turf);
rough -= saturate(WetGloss)*(.40*exposed + .60*sheen);
relief *= 1.-.38*sheen;
"""


def create_rain_ground():
    assets=ue.EditorAssetLibrary
    tools=ue.AssetToolsHelpers.get_asset_tools()
    parent=assets.load_asset(ROOT+"/M_GroundDetail")
    original=assets.load_asset(ROOT+"/MI_DuneFloor")
    if not parent or not original or original.get_editor_property("parent")!=parent:
        raise RuntimeError("Inspect Windward ground material and instance")
    name="M_RainGround"
    path=ROOT+"/"+name
    if assets.does_asset_exist(path):
        master=assets.load_asset(path)
        if not isinstance(master,ue.Material):
            raise RuntimeError("Occupied "+path)
    else:
        prop=ue.MaterialProperty.MP_BASE_COLOR
        prior=MEL.get_material_property_input_node(parent,prop)
        text=prior.get_editor_property("code")
        token="SurfaceNormal = normalize("
        if text.count(token)!=1 or "float rough =" not in text or "float shade =" not in text:
            raise RuntimeError("Review changed dune shader before deriving rain")
        master=tools.duplicate_asset(name,ROOT,parent)
        if not master or master==parent:
            raise RuntimeError("Expected independent rain graph")
        surface=MEL.get_material_property_input_node(master,prop)
        if not surface or surface==prior:
            raise RuntimeError("Expected a new ground expression")
        for key,value in (("GroundWetness",0.),("WetDarkening",.43),("WetGloss",.39)):
            pin=MEL.create_material_expression(master,ue.MaterialExpressionScalarParameter)
            pin.set_editor_property("parameter_name",key)
            pin.set_editor_property("default_value",value)
            pin.set_editor_property("group","Rain response")
            MEL.add_custom_input(surface,key)
            if not MEL.connect_material_expressions(pin,"",surface,key):
                raise RuntimeError("Cannot connect "+key)
        surface.set_editor_property("code",text.replace(token,WET+token))
        MEL.layout_material_expressions(master)
        errors=MEL.recompile_material(master)
        if errors or not assets.save_loaded_asset(master,False):
            raise RuntimeError(f"Compile or save failed for {path}: {errors}")
    name="MI_RainGround"
    path=ROOT+"/"+name
    if assets.does_asset_exist(path):
        instance=assets.load_asset(path)
        if not isinstance(instance,ue.MaterialInstanceConstant) or instance.get_editor_property("parent")!=master:
            raise RuntimeError("Occupied "+path)
        return instance
    instance=tools.duplicate_asset(name,ROOT,original)
    if not instance or instance==original:
        raise RuntimeError("Could not copy dune instance")
    MEL.set_material_instance_parent(instance,master)
    MEL.update_material_instance(instance)
    if not assets.save_loaded_asset(instance,False):
        raise RuntimeError("Cannot save "+path)
    return instance

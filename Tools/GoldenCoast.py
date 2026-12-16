"""Optional shared water surface for Windward. Run once in the rendered UE editor."""
import unreal as ue

from CoastMaterials import MEL, ROOT
from Optics import _surface
from Surf import surf_inputs
from Wash import RINGS


# All four bands are normal detail only. The long waves, displaced positions,
# time offset and horizontal Jacobian remain shared with CoastSwell.h.
CAPS = """
float detail = saturate(CoastalDetail);
float2 swellSlope = slope;
// At ordinary gain the old threshold (det < .925) can miss every crest.
// Retain the strongest breakers, admit isolated compressed peaks earlier.
float cap = smoothstep(0.035, 0.102, 1.0-det);
compression = lerp(compression, max(compression,cap*saturate(CrestLace)), detail);
"""

CHOP = """
// Bridge the gap between 25-38 m swells and sub-metre wind ripples.
// Wider bands follow gravity dispersion. Bend them by the long waves
// before fading subpixel slopes at a grazing view or a distant horizon.
float4 along = float4(0.930,0.799,0.990,0.656);
float4 crosswind = float4(-0.368,0.601,0.141,-0.755);
float4 rate = float4(0.98,1.61,2.69,4.71);
float2 wetUV = uv + 0.24*drift;
float4 windPhase = rate*(along*wetUV.x + crosswind*wetUV.y)
                 - sqrt(9.81*rate)*t + float4(0.9,3.8,1.7,5.1);
float4 visibleBand = 1.0-smoothstep(0.40,1.85,fwidth(windPhase));
float4 windGrad = cos(windPhase)*visibleBand*float4(.038,.031,.024,.017);
float2 windSea = dir*dot(windGrad,along) + across*dot(windGrad,crosswind);
float lift = (0.72 + 0.56*cap)*smoothstep(0.0,1.4,depthM);
float2 rippleSlope = slope-swellSlope;
// Trade some fast ripple motion for longer facets. Do this before wake
// events so shallow foot ripples keep their original amplitude.
slope += detail*(windSea*force*lift*clamp(WindSeaRelief,0.0,2.0)
               - rippleSlope*saturate(RippleDamping));
"""

GLINT = """
// High uniform roughness broadened the clipped sun path in fixed-phase
// tests. Narrow its lobe but keep a floor as the shorter bands disappear.
float filtered = 1.0-dot(visibleBand,float4(.38,.29,.20,.13));
float facetRough = WaterRoughness + 0.024 + clamp(WindRoughness,0.0,0.2)*force
                 + 0.016*filtered*saturate(force) + 0.020*shallows
                 + 0.39*foam + 0.014*(patches.x-0.5);
SurfaceRough = lerp(SurfaceRough, saturate(facetRough), detail);
"""


def _refine(code):
    original, _, _ = surf_inputs()
    expected = _surface(original.replace("SurfaceNormal =", RINGS + "SurfaceNormal ="))
    code = code.replace("\r\n", "\n")
    if code.strip() != expected.strip():
        raise RuntimeError("Review edited M_CoastalOptics surface before deriving water")
    for anchor, addition in (("// Three rotated fields", CAPS), ("float reach =", CHOP),
                             ("return saturate(lerp(sea", GLINT)):
        if code.count(anchor) != 1:
            raise RuntimeError("Review water graph near " + anchor)
        code = code.replace(anchor, addition + anchor)
    return code


def _master():
    name = "M_WaterSurface"
    path = ROOT + "/" + name
    assets = ue.EditorAssetLibrary
    model = ue.MaterialShadingModel.MSM_SINGLE_LAYER_WATER
    if assets.does_asset_exist(path):
        existing = assets.load_asset(path)
        if not isinstance(existing, ue.Material) or existing.get_editor_property("shading_model") != model:
            raise RuntimeError("Occupied path " + path)
        return existing
    source = assets.load_asset(ROOT + "/M_CoastalOptics")
    if not isinstance(source, ue.Material) or source.get_editor_property("shading_model") != model:
        raise RuntimeError("Expected the Coastal Optics water master")
    prop = ue.MaterialProperty.MP_BASE_COLOR
    original = MEL.get_material_property_input_node(source, prop)
    if not isinstance(original, ue.MaterialExpressionCustom):
        raise RuntimeError("Expected a custom water surface")
    code = _refine(original.get_editor_property("code"))
    material = ue.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, ROOT, source)
    if not material or material == source:
        raise RuntimeError("Cannot duplicate M_CoastalOptics")
    surface = MEL.get_material_property_input_node(material, prop)
    if not surface or surface == original:
        raise RuntimeError("Expected an independent water graph")
    for key, value in (("CoastalDetail", 1.), ("CrestLace", .76), ("WindSeaRelief", 1.),
                       ("RippleDamping", .25), ("WindRoughness", .035)):
        node = MEL.create_material_expression(material, ue.MaterialExpressionScalarParameter)
        node.set_editor_property("parameter_name", key)
        node.set_editor_property("group", "Wind Sea")
        node.set_editor_property("default_value", value)
        MEL.add_custom_input(surface, key)
        if not MEL.connect_material_expressions(node, "", surface, key):
            raise RuntimeError("Cannot connect " + key)
    surface.set_editor_property("code", code)
    MEL.layout_material_expressions(material)
    errors = MEL.recompile_material(material)
    if errors or not assets.save_loaded_asset(material, False):
        raise RuntimeError(f"Compile or save failed for {path}: {errors}")
    return material


def create_golden_coast():
    """Copy the Clear Cove overrides. Set CoastalDetail to zero for an A/B comparison."""
    name = "MI_GoldenCoast"
    path = ROOT + "/" + name
    assets = ue.EditorAssetLibrary
    if assets.does_asset_exist(path):
        existing = assets.load_asset(path)
        if not isinstance(existing, ue.MaterialInstanceConstant):
            raise RuntimeError("Occupied path " + path)
        return existing
    original = assets.load_asset(ROOT + "/MI_ClearCove")
    if not isinstance(original, ue.MaterialInstanceConstant):
        raise RuntimeError("Expected MI_ClearCove")
    master = _master()
    instance = ue.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, ROOT, original)
    if not instance or instance == original:
        raise RuntimeError("Cannot duplicate MI_ClearCove")
    MEL.set_material_instance_parent(instance, master)
    MEL.update_material_instance(instance)
    if not assets.save_loaded_asset(instance, False):
        raise RuntimeError("Cannot save " + path)
    return instance

"""Author an optional Single Layer Water master in a rendered UE 5.9 editor."""
import unreal as ue

from CoastMaterials import MEL, ROOT
from Surf import SHORE
from Wash import RINGS


# Match the four native Single Layer Water Material Output inputs in order.
# The node expects inverse cm. The scene depth under the displaced surface
# determines transmission, independently of the vertex depth used for surf.
VOLUME = (
    ("ScatterPerCm", (.00012, .00038, .00044)),
    ("AbsorbPerCm", (.0033, .0016, .0011)),
    ("PhaseG", .12),
    ("SeabedLight", 1.0),
)


def _surface(code):
    # Keep the source wave and wake calculations. Reduce continuous wash
    # before adding the four player pulses so they retain their full gain.
    code = code.replace("\r\n", "\n")
    old = SHORE.replace("SurfaceNormal =", RINGS + "SurfaceNormal =").strip()
    if not code.rstrip().endswith(old):
        raise ValueError("Review edited Shore Wash surface before deriving optics")
    surf = SHORE.split("float breaker =", 1)[0] + """
float breaker = edge*(0.05 + 0.77*froth + 0.09*patches.x);
float backwash = wash*(0.035 + 0.46*froth*froth);
float shoreFoam = (breaker + backwash)*(0.72 + 0.36*force);
float offshoreFoam = 0.36*compression*smoothstep(0.38, 0.72, field)*force;
float foam = saturate(FoamStrength*(shoreFoam + offshoreFoam));
""" + RINGS + """
// Opacity weights the diffuse surface against light from the water volume.
// Keep only a trace of the painted tint where the bottom is visible.
float shallows = exp(-0.62*depthM);
float3 sea = lerp(DeepWater.rgb, Shallows.rgb, shallows);
SurfaceOpacity = lerp(0.032, 0.89, foam);
SurfaceNormal = normalize(float3(-slope * WaveRelief * (1.0-0.45*foam), 1.0));
SurfaceRough = saturate(WaterRoughness + 0.027 + 0.080*force
    + 0.035*shallows + 0.39*foam + 0.024*(patches.x-0.5));
return saturate(lerp(sea, FoamTint.rgb, smoothstep(0.0, 0.65, foam)));
"""
    return code.replace(old, surf)


def create_optics():
    """Return M_CoastalOptics. Preserve existing assets and the Shore Wash fallback."""
    name = "M_CoastalOptics"
    path = ROOT + "/" + name
    assets = ue.EditorAssetLibrary
    model = ue.MaterialShadingModel.MSM_SINGLE_LAYER_WATER
    if assets.does_asset_exist(path):
        existing = assets.load_asset(path)
        if not isinstance(existing, ue.Material) or existing.get_editor_property("shading_model") != model:
            raise RuntimeError(f"Occupied material path {path}")
        return existing

    origin = assets.load_asset(ROOT + "/M_ShoreWash")
    prop = ue.MaterialProperty
    original = MEL.get_material_property_input_node(origin, prop.MP_BASE_COLOR)
    if not isinstance(original, ue.MaterialExpressionCustom):
        raise RuntimeError("Expected the Shore Wash surface")
    code = _surface(original.get_editor_property("code"))
    material = ue.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, ROOT, origin)
    if not material or material == origin:
        raise RuntimeError("Could not duplicate M_ShoreWash")
    surface = MEL.get_material_property_input_node(material, prop.MP_BASE_COLOR)
    if not surface or surface == original:
        raise RuntimeError("Expected an independent surface graph")

    def parameter(key, value, y):
        vector = isinstance(value, tuple)
        kind = ue.MaterialExpressionVectorParameter if vector else ue.MaterialExpressionScalarParameter
        node = MEL.create_material_expression(material, kind, -1050, y)
        node.set_editor_property("parameter_name", key)
        node.set_editor_property("group", "Coastal Optics")
        node.set_editor_property("default_value", ue.LinearColor(*value, 1.) if vector else value)
        return node

    # Editing a parameter triggers an intermediate compilation. Build these
    # first so there is never an unconnected water output during those edits.
    sources = [parameter(key, value, -1920 + i*230) for i, (key, value) in enumerate(VOLUME)]
    water = MEL.create_material_expression(material, ue.MaterialExpressionSingleLayerWaterMaterialOutput,
                                           -470, -1600)
    pins = MEL.get_material_expression_input_names(water)
    if len(pins) != len(VOLUME):
        raise RuntimeError(f"Review water output inputs {pins}")
    for i, source in enumerate(sources):
        if not MEL.connect_material_expressions(source, "", water, pins[i]):
            raise RuntimeError(f"Unconnected water input {pins[i]}")

    MEL.add_custom_output(surface, "SurfaceOpacity", ue.CustomMaterialOutputType.CMOT_FLOAT1)
    surface.set_editor_property("code", code)
    # Nonmetallic water's normal-incidence reflectance is about 2%.
    specular = parameter("WaterSpecular", .255, -960)
    if not MEL.connect_material_property(specular, "", prop.MP_SPECULAR):
        raise RuntimeError("Unconnected water specular")
    if not MEL.connect_material_property(surface, "SurfaceOpacity", prop.MP_OPACITY):
        raise RuntimeError("Unconnected water opacity")
    material.set_editor_property("shading_model", model)
    errors = MEL.recompile_material(material)
    if errors or material.get_editor_property("shading_model") != model:
        raise RuntimeError(f"Check Single Layer Water compilation for {path}: {errors}")
    if not assets.save_loaded_asset(material, False):
        raise RuntimeError(f"Save failed for {path}")
    ue.log(f"Created {path} with Single Layer Water")
    return material


def create_clear_cove():
    """Optional lower-roughness coastal instance. Author once, then edit by hand."""
    name = "MI_ClearCove"
    path = ROOT + "/" + name
    if ue.EditorAssetLibrary.does_asset_exist(path):
        current = ue.EditorAssetLibrary.load_asset(path)
        if not isinstance(current, ue.MaterialInstanceConstant):
            raise RuntimeError(f"Occupied instance path {path}")
        return current
    master = create_optics()
    instance = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        name, ROOT, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(instance, master)
    for key, value in (("WaterRoughness", .060), ("PhaseG", 0.)):
        if not MEL.set_material_instance_scalar_parameter_value(instance, key, value):
            raise RuntimeError(f"Missing {key}")
    MEL.update_material_instance(instance)
    if not ue.EditorAssetLibrary.save_loaded_asset(instance, False):
        raise RuntimeError(f"Save failed for {path}")
    return instance

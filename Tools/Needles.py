"""Optional, editable masked foliage material for SM_Fir in a rendered UE editor."""
import unreal as ue

from CoastMaterials import MEL, ROOT


# SM_Fir uses one material slot. All needle vertices have G > R and every
# wood vertex has R > G. UV0 follows each spray from hinge to tip, with the
# centreline at U=.5. Keep the stem solid and close subpixel gaps in the
# distance. No textures, camera-dependent noise or extra geometry.
NEEDLES = """
float foliage = step(Palette.r, Palette.g);
float lateral = SprayUV.x-0.5;
float radius = abs(lateral);
float along = SprayUV.y;
float phase = along*24.0 - radius*11.0 + 0.43*step(0.0, lateral) + Variation;
float footprint = fwidth(phase);
float row = floor(phase);
float jitter = frac(row*0.618034 + Variation*3.7);
float vein = abs(frac(phase)-0.5 + 0.10*(jitter-0.5));
float outer = saturate(radius*3.35);
float span = saturate(NeedleDensity + 0.16*(jitter-0.5) - 0.31*outer);
float detail = saturate(1.29-2.75*footprint);
float centre = saturate(1.25-33.0*radius);
CanopyCoverage = lerp(1.0, saturate(0.5+span-vein+centre+0.6*(1.0-detail)), foliage);

// Keep the twig darker than the needles. Finer ribs disappear sooner
// than silhouette detail. Limit transmission to the foliage.
float rib = abs(frac(phase*3.0)-0.5)-0.25;
float blade = lerp(1.0, 1.23-0.75*vein+0.25*(jitter-0.5), detail);
blade += rib*0.64*saturate(1.36-7.14*footprint);
float stem = centre*detail;
float3 needles = Palette.rgb*blade*lerp(float3(1.0,1.0,1.0),float3(1.1,0.50,0.40),stem);
float3 light = Tint.rgb*(0.85+0.29*Variation);
BackScatter = saturate(needles*light*float3(1.16,1.0,0.74)
                       *saturate(NeedleTransmission)*foliage*(1.0-stem));

// The trunk unwraps once around U. Use integer periods across the seam.
float twist = sin(along*6.1+sin(SprayUV.x*25.132741));
float ridge = SprayUV.x*31.0 + 0.34*twist + 0.14*sin(along*19.2);
float keep = saturate(1.24-2.0*fwidth(ridge));
float crack = 1.0-smoothstep(0.025,0.19,abs(frac(ridge)-0.5));
float plate = abs(frac(ridge*2.0+0.13*twist)-0.5)-0.25;
float3 bark = Palette.rgb*float3(0.83,0.87,0.90)
            * (1.0+keep*saturate(BarkContrast)*(0.11-0.65*crack+0.58*plate));
return saturate(lerp(bark,needles,foliage)*light);
"""


def create_needles():
    """Return M_FirNeedles. Keep M_BreezeSpruce and the original wind graph."""
    assets = ue.EditorAssetLibrary
    name = "M_FirNeedles"
    path = ROOT + "/" + name
    if assets.does_asset_exist(path):
        existing = assets.load_asset(path)
        if not isinstance(existing, ue.Material):
            raise RuntimeError("Occupied path " + path)
        return existing

    prop = ue.MaterialProperty
    source = assets.load_asset(ROOT + "/M_BreezeSpruce")
    if not isinstance(source, ue.Material):
        raise RuntimeError("Expected M_BreezeSpruce")
    original = MEL.get_material_property_input_node(source, prop.MP_BASE_COLOR)
    if not isinstance(original, ue.MaterialExpressionCustom) or not {
            "Palette", "Tint", "Variation"}.issubset(MEL.get_material_expression_input_names(original)):
        raise RuntimeError("Review the source palette before deriving needles")
    material = ue.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, ROOT, source)
    if not material or material == source:
        raise RuntimeError("Cannot duplicate M_BreezeSpruce")
    surface = MEL.get_material_property_input_node(material, prop.MP_BASE_COLOR)
    if not surface or surface == original:
        raise RuntimeError("Expected an independent foliage graph")

    def param(key, value):
        node = MEL.create_material_expression(material, ue.MaterialExpressionScalarParameter)
        node.set_editor_property("parameter_name", key)
        node.set_editor_property("default_value", value)
        node.set_editor_property("group", "Conifer")
        return node

    pins = {
        "SprayUV": MEL.create_material_expression(material, ue.MaterialExpressionTextureCoordinate),
        "NeedleDensity": param("NeedleDensity", .465),
        "NeedleTransmission": param("NeedleTransmission", .57),
        "BarkContrast": param("BarkContrast", .85),
    }
    for key, node in pins.items():
        MEL.add_custom_input(surface, key)
        if not MEL.connect_material_expressions(node, "", surface, key):
            raise RuntimeError("Cannot connect " + key)
    MEL.add_custom_output(surface, "CanopyCoverage", ue.CustomMaterialOutputType.CMOT_FLOAT1)
    MEL.add_custom_output(surface, "BackScatter", ue.CustomMaterialOutputType.CMOT_FLOAT3)
    surface.set_editor_property("code", NEEDLES)
    if not MEL.connect_material_property(surface, "CanopyCoverage", prop.MP_OPACITY_MASK):
        raise RuntimeError("Unconnected needle mask")
    if not MEL.connect_material_property(surface, "BackScatter", prop.MP_SUBSURFACE_COLOR):
        raise RuntimeError("Unconnected foliage transmission")
    material.set_editor_property("two_sided", True)
    material.set_editor_property("opacity_mask_clip_value", .5)
    material.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
    material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    MEL.layout_material_expressions(material)
    errors = MEL.recompile_material(material)
    if errors or not assets.save_loaded_asset(material, False):
        raise RuntimeError(f"Failed to compile or save {path}: {errors}")
    ue.log(f"Created {path} for SM_Fir")
    return material


def create_open_fir():
    """Preserve hand edits when reusing the instance."""
    name = "MI_OpenFir"
    path = ROOT + "/" + name
    if ue.EditorAssetLibrary.does_asset_exist(path):
        material = ue.EditorAssetLibrary.load_asset(path)
        if not isinstance(material, ue.MaterialInstanceConstant):
            raise RuntimeError(f"Occupied instance path {path}")
        return material
    master = create_needles()
    instance = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        name, ROOT, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(instance, master)
    for key, value in (("NeedleDensity", .38), ("NeedleTransmission", .45)):
        if not MEL.set_material_instance_scalar_parameter_value(instance, key, value):
            raise RuntimeError(f"Missing {key}")
    MEL.update_material_instance(instance)
    if not ue.EditorAssetLibrary.save_loaded_asset(instance, False):
        raise RuntimeError(f"Save failed for {path}")
    return instance

"""Derive a separate, editable Windward ground material in the UE editor."""
import unreal as ue

from CoastMaterials import MEL, ROOT
from Meadow import MEADOW


# Reuse the meadow's terrain palette, four filtered fields and beach datum.
# All detail is surface shading. The generated island and collision stay fixed.
DETAIL = """
float strength = saturate(DetailStrength);
float stone = 1.0-smoothstep(0.016,0.060,VertexData.g-VertexData.b);
float sod = smoothstep(-0.14,0.16,0.76*field.z + field.w*0.52 + patchiness*0.48);
float humus = turf*(1.0-sod)*(1.0-0.64*cover)*strength*saturate(SoilExposure);
float3 sward = base*lerp(float3(0.81,0.79,0.69),float3(0.53,0.91,0.76),sod);
base = lerp(base,sward,turf*strength);
base = lerp(base,float3(0.073,0.044,0.022)*(1.0+field.y*0.49),humus);

// Sharpen the boundary between raised moss and soil. Ease the wet gloss
// where small sediment ridges are still exposed to the air.
float ridge = saturate(1.0-abs(field.z*3.8+field.w));
float relief = 1.0+strength*(0.64*turf + 0.36*stone + 0.29*ridge - 0.15*damp);
float rough = DryRoughness - 0.43*damp + 0.14*grain
            + strength*(0.09*damp + 0.10*field.z - 0.07*stone) - 0.10*humus;
float shade = clamp(1.0 + grain - 0.23*speckle, 0.38, 1.52)*(1.0 - 0.48*damp);
shade *= 1.0+strength*GrainContrast*(0.30*field.z + 0.42*field.w - 0.055*ridge);

// Jittered ellipses become narrow fallen sprigs in turf and rounded grit
// on the beach. Keep each profile inside its cell and filter across its
// narrow axis. Evaluate derivatives before the optional near-field work.
float2 grid = float2(dot(uv,float2(0.8,0.6)),dot(uv,float2(-0.6,0.8)))*5.8;
float2 pixel = fwidth(grid);
float footprint = max(pixel.x,pixel.y);
float nearby = strength*saturate(LooseCover)*(1.0-smoothstep(0.09,0.29,footprint));
[branch] if (nearby > 0.0)
{
    uint2 cell = asuint(int2(floor(grid)));
    uint key = (cell.x*0x8da6b343u) ^ (cell.y*0xd8163841u);
    key = (key ^ (key >> 16u))*0x7feb352du;
    key ^= key >> 15u;
    float4 h = float4((key >> uint4(0,8,16,24)) & 255u)/255.0;
    float2 offset = frac(grid)-0.5 + 0.26*(h.xy-0.5);
    float angle = 3.141593*h.z;
    float2 axis = float2(cos(angle),sin(angle));
    float2 side = float2(-axis.y,axis.x);
    float twig = turf*step(0.26,h.w);
    float2 size = lerp(float2(0.13,0.086),float2(0.31,0.033),twig)*(0.56+0.51*h.w);
    float2 local = float2(dot(axis,offset),dot(side,offset))/size;
    float mound = saturate(1.0-dot(local,local));
    float weight = nearby*saturate(1.42-0.85*footprint/size.y);
    float fleck = weight*mound;
    float3 pebble = lerp(float3(0.071,0.064,0.049),float3(0.31,0.27,0.21),h.y);
    float3 litter = lerp(float3(0.061,0.039,0.017),float3(0.29,0.19,0.075),h.x);
    base = lerp(base,lerp(pebble,litter,twig),saturate(fleck*1.8));
    float2 downhill = axis*(local.x*size.y/size.x) + side*local.y;
    slope -= 4.2*fleck*float2(dot(downhill,float2(0.8,-0.6)),dot(downhill,float2(0.6,0.8)));
    rough -= fleck*(0.13-0.08*twig);
}
SurfaceNormal = normalize(float3(-slope*GrainRelief*(0.78+0.56*turf)*relief,1));
SurfaceRough = clamp(rough,0.12,1.0);
return saturate(base * GroundTint.rgb * shade);
"""


def create_ground_detail():
    """Return M_GroundDetail. Set DetailStrength to zero for the original appearance."""
    name = "M_GroundDetail"
    path = ROOT + "/" + name
    assets = ue.EditorAssetLibrary
    if assets.does_asset_exist(path):
        existing = assets.load_asset(path)
        if not isinstance(existing, ue.Material):
            raise RuntimeError("Occupied path " + path)
        return existing
    source = assets.load_asset(ROOT + "/M_Meadow")
    if not isinstance(source, ue.Material):
        raise RuntimeError("Missing M_Meadow")
    prop = ue.MaterialProperty.MP_BASE_COLOR
    original = MEL.get_material_property_input_node(source, prop)
    if not isinstance(original, ue.MaterialExpressionCustom):
        raise RuntimeError("Expected the meadow surface graph")
    code = original.get_editor_property("code").replace("\r\n", "\n")
    if code.strip() != MEADOW.strip():
        raise RuntimeError("Review the edited M_Meadow before deriving detail")
    material = ue.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, ROOT, source)
    if not material or material == source:
        raise RuntimeError("Cannot derive M_GroundDetail")
    surface = MEL.get_material_property_input_node(material, prop)
    if not surface or surface == original:
        raise RuntimeError("Expected an independent meadow graph")
    for key, default in (("DetailStrength", 1.0), ("SoilExposure", .84), ("LooseCover", .92)):
        node = MEL.create_material_expression(material, ue.MaterialExpressionScalarParameter)
        node.set_editor_property("parameter_name", key)
        node.set_editor_property("group", "Ground Detail")
        node.set_editor_property("default_value", default)
        MEL.add_custom_input(surface, key)
        if not MEL.connect_material_expressions(node, "", surface, key):
            raise RuntimeError("Cannot connect " + key)
    surface.set_editor_property("code", code.split("SurfaceNormal =", 1)[0] + DETAIL)
    MEL.layout_material_expressions(material)
    errors = MEL.recompile_material(material)
    if errors or not assets.save_loaded_asset(material, False):
        raise RuntimeError(f"Compile or save failed for {path}: {errors}")
    ue.log(f"Created {path} from M_Meadow")
    return material


def create_dune_floor():
    """Return a muted clearing preset, preserving any existing instance edits."""
    name = "MI_DuneFloor"
    path = ROOT + "/" + name
    assets = ue.EditorAssetLibrary
    if assets.does_asset_exist(path):
        existing = assets.load_asset(path)
        if not isinstance(existing, ue.MaterialInstanceConstant):
            raise RuntimeError("Occupied path " + path)
        return existing
    master = assets.load_asset(ROOT + "/M_GroundDetail")
    if not isinstance(master, ue.Material):
        raise RuntimeError("Create M_GroundDetail first")
    instance = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        name, ROOT, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    if not instance:
        raise RuntimeError("Cannot create " + path)
    MEL.set_material_instance_parent(instance, master)
    for key, value in (("DetailStrength", .57), ("LooseCover", .16), ("SoilExposure", .51),
                       ("GrainContrast", .66), ("GrainRelief", .106)):
        if not MEL.set_material_instance_scalar_parameter_value(instance, key, value):
            raise RuntimeError("Missing " + key)
    if not MEL.set_material_instance_vector_parameter_value(
            instance, "GroundTint", ue.LinearColor(.80, .68, .74, 1.)):
        raise RuntimeError("Missing GroundTint")
    MEL.update_material_instance(instance)
    if not assets.save_loaded_asset(instance, False):
        raise RuntimeError("Cannot save " + path)
    return instance

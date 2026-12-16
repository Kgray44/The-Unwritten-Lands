"""Windward foliage. Author independent wind variants in the UE editor."""
import unreal as ue

from Breeze import _travelling_wave
from CoastMaterials import MEL, ROOT
from GroveArt import _WIND


# GustStrength is the existing pin connected to the GustGain parameter.
# Use the original 12 m/s travelling front and the shared simulation clock.
AIR = """
float speed = length(WindVelocity.xy);
float2 dir = WindVelocity.xy / max(speed,0.001);
float2 side = float2(-dir.y,dir.x);
float drive = speed/(11.0 + .39*speed)*smoothstep(0.0,3.0,speed);
float3x3 axes = (float3x3)GetInstanceToWorldDF(Parameters).M;
float3 rel = mul(LocalCm.xyz,axes);
float zScale = length(axes[2]);
float phase = PlantSeed*6.283185;
float2 centre = PositionCm.xy - rel.xy;
float t = ClockSeconds + TimeOffset - dot(centre,dir)/1200.0 - LAG;
float gust = saturate(GustStrength)*smoothstep(.2,1.0,sin(.42*t));
float load = drive*(.76 + .58*gust);
"""

GRASS = """
// Marram anchors every blade at -6 cm. UV V runs base to tip in all
// three LODs, and alpha is blade flexibility times V squared.
float u = saturate(BladeUV.y);
float height = max(0.0,LocalCm.z+6.0)*zScale;
float weight = u*(.65 + .35*saturate(Flex/max(u*u,.02)));
float tuft = dot(LocalCm.xy,float2(.037,.054));
float surge = sin(t*3.96 + phase*.20 + tuft*.42);
float flick = sin(t*10.8 + phase + tuft);
float swing = sin(t*5.3 + phase*.43 + tuft*.71);
float2 lean = dir*(1.17+.44*surge+.17*flick*Flutter)
            + side*(.48*swing+.13*flick*Flutter);
// Bend along the supporting slope and shorten the vertical projection
// so leaning blades do not stretch or slide out of the ground.
float3 up = axes[2]/max(.001,zScale);
float3 bend = float3(lean,0)*weight*load*clamp(BendCm/6.0,0.0,2.0);
bend -= up*dot(bend,up);
float3 offset = (normalize(up+bend)-up)*height;
return offset*min(1.0,43.0/max(length(offset),.001));
"""

FIR = """
// Bend the whole leader on one phase. Keep roots and the player-height
// collision trunk still. Branch alpha already includes stem flexibility.
float h = saturate((LocalCm.z-170.0)/830.0);
float stemWeight = saturate((LocalCm.z-340.0)/660.0);
float branch = saturate(Flex-.24*stemWeight*stemWeight);
float bough = branch*smoothstep(34.0,116.0,LocalCm.z);
float roll = sin(1.87*t+.48*phase);
float sway = sin(2.42*t+phase);
float2 crown = dir*(.93+.50*roll) + side*(.44*sway);
float2 stem = crown*h*h*clamp(CrownCm,0.0,150.0);
float twist = dot(rel.xy,side)*.011 + LocalCm.z*.016;
float flap = sin(4.18*t+twist+phase);
float tip = sin(8.35*t+twist*1.8+phase*.71)*Flutter;
float2 limb = dir*(.91+.47*flap+.13*tip) + side*(.34*sway+.18*tip);
float reach = bough*clamp(BoughCm,0.0,60.0);
float gain = load*clamp(BendCm/8.0,0.0,2.0)*zScale;
float lift = reach*(.34*flap+.15*tip) - .055*length(stem);
float3 offset = float3(stem+limb*reach,lift)*gain;
return offset*min(1.0,235.0/max(length(offset),.001));
"""


def _derive(tree):
    name, source_name, lag = (("M_GaleFir", "M_FirNeedles", .65) if tree
                              else ("M_GaleGrass", "M_BreezeGrass", .10))
    assets = ue.EditorAssetLibrary
    path = ROOT + "/" + name
    if assets.does_asset_exist(path):
        existing = assets.load_asset(path)
        if not isinstance(existing, ue.Material):
            raise RuntimeError("Occupied path " + path)
        return existing
    source = assets.load_asset(ROOT + "/" + source_name)
    if not isinstance(source, ue.Material):
        raise RuntimeError("Missing " + source_name)
    prop = ue.MaterialProperty.MP_WORLD_POSITION_OFFSET
    old = MEL.get_material_property_input_node(source, prop)
    if (not isinstance(old, ue.MaterialExpressionCustom) or
            old.get_editor_property("code").replace("\r\n", "\n").strip()
            != _travelling_wave(_WIND, lag).strip()):
        raise RuntimeError("Review edited wind graph in " + source_name)
    material = ue.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, ROOT, source)
    if not material or material == source:
        raise RuntimeError("Cannot duplicate " + source_name)
    motion = MEL.get_material_property_input_node(material, prop)
    if not motion or motion == old:
        raise RuntimeError("Expected independent motion")

    def pin(key, kind, output="", value=None):
        node = MEL.create_material_expression(material, kind)
        if value is not None:
            node.set_editor_property("parameter_name", key)
            node.set_editor_property("default_value", value)
            node.set_editor_property("group", "Wind Response")
        MEL.add_custom_input(motion, key)
        if not MEL.connect_material_expressions(node, output, motion, key):
            raise RuntimeError("Cannot connect " + key)

    pin("LocalCm", ue.MaterialExpressionLocalPosition, "XYZ")
    pin("PlantSeed", ue.MaterialExpressionPerInstanceRandom)
    pin("Flutter", ue.MaterialExpressionScalarParameter, value=1.)
    if tree:
        pin("CrownCm", ue.MaterialExpressionScalarParameter, value=91.)
        pin("BoughCm", ue.MaterialExpressionScalarParameter, value=42.)
    else:
        pin("BladeUV", ue.MaterialExpressionTextureCoordinate)
    motion.set_editor_property("code", AIR.replace("LAG", str(lag)) + (FIR if tree else GRASS))
    MEL.layout_material_expressions(material)
    errors = MEL.recompile_material(material)
    if errors or not assets.save_loaded_asset(material, False):
        raise RuntimeError(f"Compile or save failed for {path}: {errors}")
    return material


def create_gale():
    """Return the grass master and a fir instance with MI_OpenFir's overrides."""
    grass = _derive(False)
    name = "MI_GaleFir"
    assets = ue.EditorAssetLibrary
    path = ROOT + "/" + name
    if assets.does_asset_exist(path):
        existing = assets.load_asset(path)
        if not isinstance(existing, ue.MaterialInstanceConstant):
            raise RuntimeError("Occupied path " + path)
        return grass, existing
    original = assets.load_asset(ROOT + "/MI_OpenFir")
    if not isinstance(original, ue.MaterialInstanceConstant):
        raise RuntimeError("Missing MI_OpenFir")
    fir = _derive(True)
    instance = ue.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, ROOT, original)
    if not instance or instance == original:
        raise RuntimeError("Cannot duplicate MI_OpenFir")
    MEL.set_material_instance_parent(instance, fir)
    MEL.update_material_instance(instance)
    if not assets.save_loaded_asset(instance, False):
        raise RuntimeError("Cannot save " + path)
    return grass, instance

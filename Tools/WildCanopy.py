"""Create independent foliage materials with locally shared, irregular wind."""
import unreal as ue

from CoastMaterials import MEL, ROOT
from Gale import AIR, FIR, GRASS
from WindField import FIELD


RESPONSE = """
float gust = saturate(GustStrength)*front;
// Per-instance stiffness and recovery speed stay fixed for the life of the
// plant. Never multiply elapsed time by the changing wind or gust strength.
float spring = .80 + .41*frac(PlantSeed*7.13+.17);
float load = drive*(.73+.57*gust)*(.86+.28*frac(PlantSeed*3.61+.4));
float beat = seconds*spring;

// Sample two smooth, independent envelopes. The end of each interpolation
// is the exact start of the next. No per-frame random state or texture.
float2 cycle = beat*RATES + float2(7.31,13.27)*PlantSeed;
float2 cell = floor(cycle);
float2 fade = smoothstep(0.0,1.0,frac(cycle));
float4 knots = cell.xxyy + float4(0,1,0,1);
float4 noise4 = frac(knots*float4(.1031,.1031,.13787,.13787)+PlantSeed);
noise4 *= noise4+33.33;
noise4 = frac(noise4*noise4*2.0);
float2 drift = lerp(noise4.xz,noise4.yw,fade)*2.0-1.0;
"""

BLADES = """
// Shear across each patch, preserving a common push as a front arrives.
float tuft = dot(rel.xy,side)*.032 + dot(rel.xy,dir)*.016;
float rush = .69*eddy + .73*drift.x + .36*ripple;
float swing = .73*drift.y + .52*ripple + .43*sin(beat*4.27+phase+tuft+.92*eddy);
float flick = sin(beat*10.09 + phase + tuft + 1.24*ripple + drift.y)
              * Flutter*(.65 + .39*gust + .26*drift.x);
float2 lean = dir*(1.17+.51*rush+.19*flick) + side*(.56*swing+.15*flick);
"""

BOUGHS = """
// The leader responds to the broad front. Needles recover sooner and
// move more in exposed gusts. Shared stem motion keeps the hinges together.
float roll = .84*drift.x + .48*eddy + .34*sin(beat*1.73+phase+.83*drift.y);
float sway = .87*drift.y + .57*eddy + .36*sin(beat*2.27+phase+.75*drift.x);
float2 crown = dir*(.93+.54*roll) + side*(.49*sway);
float2 stem = crown*h*h*clamp(CrownCm,0.0,150.0);
float twist = dot(rel.xy,side)*.011 + LocalCm.z*.016;
float flap = .68*sin(beat*4.05+twist+phase+drift.x+.86*ripple) + .44*ripple + .26*drift.y;
float tip = sin(beat*8.41+twist*1.8+phase+1.31*ripple+drift.y)
            * Flutter*(.62+.51*gust+.24*drift.x);
"""


def _motion(tree):
    # Reuse Gale's instance coordinates, original root weights, bending
    # geometry and displacement bounds. Only the forcing changes.
    lag = ".65" if tree else ".10"
    rates = "float2(.81,1.09)" if tree else "float2(1.76,2.31)"
    code = AIR[:AIR.index("float t =")] + f"float seconds = ClockSeconds + TimeOffset - {lag};\n"
    code += FIELD + RESPONSE.replace("RATES", rates)
    if tree:
        return code + FIR[:FIR.index("float roll =")] + BOUGHS + FIR[FIR.index("float2 limb ="):]
    return code + GRASS[:GRASS.index("float tuft =")] + BLADES + GRASS[GRASS.index("// Bend along"):]


def _load(name, kind):
    value = ue.EditorAssetLibrary.load_asset(ROOT + "/" + name)
    if not isinstance(value, kind):
        raise RuntimeError("Missing or unexpected asset " + name)
    return value


def _duplicate(name, source):
    result = ue.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, ROOT, source)
    if not result or result == source:
        raise RuntimeError("Cannot duplicate for " + name)
    return result


def _derive(tree):
    suffix = "Fir" if tree else "Grass"
    name = "M_Wild" + suffix
    assets = ue.EditorAssetLibrary
    if assets.does_asset_exist(ROOT + "/" + name):
        return _load(name, ue.Material)
    source = _load("M_Gale" + suffix, ue.Material)
    prop = ue.MaterialProperty.MP_WORLD_POSITION_OFFSET
    old = MEL.get_material_property_input_node(source, prop)
    expected = AIR.replace("LAG", "0.65" if tree else "0.1") + (FIR if tree else GRASS)
    if (not isinstance(old, ue.MaterialExpressionCustom) or
            old.get_editor_property("code").replace("\r\n", "\n").strip() != expected.strip()):
        raise RuntimeError("Review edited Gale motion for " + suffix)
    code = _motion(tree)
    result = _duplicate(name, source)
    node = MEL.get_material_property_input_node(result, prop)
    if not node or node == old:
        raise RuntimeError("Expected an independent wind graph")
    node.set_editor_property("code", code)
    errors = MEL.recompile_material(result)
    if errors or not assets.save_loaded_asset(result, False):
        raise RuntimeError(f"Cannot compile or save {name} {errors}")
    return result


def create_wild_canopy():
    """Return M_WildGrass and MI_WildFir with the existing fir overrides."""
    grass = _derive(False)
    name = "MI_WildFir"
    assets = ue.EditorAssetLibrary
    if assets.does_asset_exist(ROOT + "/" + name):
        return grass, _load(name, ue.MaterialInstanceConstant)
    original = _load("MI_GaleFir", ue.MaterialInstanceConstant)
    fir = _derive(True)
    instance = _duplicate(name, original)
    MEL.set_material_instance_parent(instance, fir)
    MEL.update_material_instance(instance)
    if not assets.save_loaded_asset(instance, False):
        raise RuntimeError("Cannot save " + name)
    return grass, instance

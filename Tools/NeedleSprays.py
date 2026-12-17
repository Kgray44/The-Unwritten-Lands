"""Author a separate native material pair for wind-blown fir sprays."""
import unreal as ue

from CanopyBreak import _motion
from CoastMaterials import MEL, ROOT
from ForestDetail import FIR
from WildCanopy import _duplicate, _load


# SM_Fir's twig runs along U=.5. Place staggered side shoots on that axis,
# then grow needles from *both* sides of each shoot. Filter the two scales
# separately, so a branch can read against the sky after its needles merge.
SHOOTS = """
    float x = u-.5;
    float r = abs(x);
    float seed = Variation+.43*step(0.,x);
    float pitch = t*(7.8+1.7*Variation)-r*(4.3+2.2*t)+.35*growth+seed;
    float2 shift = frac(floor(pitch)*float2(.618034,.291221)+seed*float2(3.2,7.61));
    float crossShoot = frac(pitch)-.5+.18*(shift.x-.5);
    float d = abs(crossShoot);
    float area = footprint.x+.24*footprint.y;
    float fine = saturate(1.68-83.*area);
    float group = saturate(1.52-15.*(footprint.x+1.3*footprint.y));
    float envelope = saturate(4.*t*(1.-t));
    float reach = .030+envelope*(.240+.17*(shift.y-.5)*group+.033*growth);
    float tip = reach*clamp(SprayWidth,.6,1.5)-r;
    float width = .40+.15*(shift.x-.5)-.47*r;
    float tuft = min(4.3*tip-d*.59,width-d);
    float edge = lerp(4.3*tip,tuft,group);
    float needle = r*(39.+11.*shift.y)-d*(1.64+.8*shift.x)+seed;
    float strand = abs(frac(needle)-.5);
    float rib = saturate(1.15-16.*d);
    float gap = NeedleDensity+.072-.42*d+.16*rib-strand;
    float axis = saturate(1.18-56.*r);
    CanopyCoverage = saturate(.5+max(axis-.29,min(edge,lerp(.19,gap,fine))));

    // Smaller, darker backlit lobes with a woody centre and brighter tips.
    float grain = group*(.32*(shift.y-.5)-.26*d)+fine*(.27-1.02*strand);
    float shade = .70+.17*t+.11*growth+grain;
    float stem = (axis+.41*rib)*group;
    pigment = Palette.rgb*shade*lerp(float3(.77,.90,.86),float3(1.,.45,.26),saturate(stem));
    BackScatter = saturate(pigment*light*float3(.58,.54,.34)
                          *saturate(NeedleTransmission)*(1.-saturate(stem)));
    FiberNormal = normalize(float3(.23*x,.61*crossShoot*group,1.));
"""

SURFACE = FIR[:FIR.index("    float x =")] + SHOOTS + FIR[FIR.index("}\nelse\n{"):]

# Fade the whole tree, including persistent growth, before the HISM cutoff.
# Use one distance per instance so no hinge can drift away from its parent.
WIND = _motion(True).replace(
    "return offset*min(",
    "float windFade = 1.-smoothstep(8500.,13500.,distance(centre,EyeCm.xy));\n"
    "return windFade*offset*min(")


def _master():
    assets = ue.EditorAssetLibrary
    name = "M_NeedleSprays"
    if assets.does_asset_exist(ROOT + "/" + name):
        return _load(name, ue.Material)
    source = _load("M_ForestFir", ue.Material)
    prop = ue.MaterialProperty
    get = MEL.get_material_property_input_node
    for pin, expected in ((prop.MP_BASE_COLOR, FIR), (prop.MP_WORLD_POSITION_OFFSET, _motion(True))):
        node = get(source, pin)
        if (not isinstance(node, ue.MaterialExpressionCustom) or
                node.get_editor_property("code").replace("\r\n", "\n").strip() != expected.strip()):
            raise RuntimeError("Review edited M_ForestFir before deriving sprays")
    if WIND.count("EyeCm") != 1:
        raise RuntimeError("Review canopy wind output")
    master = _duplicate(name, source)
    surface = get(master, prop.MP_BASE_COLOR)
    wind = get(master, prop.MP_WORLD_POSITION_OFFSET)
    if (not surface or not wind or surface == get(source, prop.MP_BASE_COLOR)
            or wind == get(source, prop.MP_WORLD_POSITION_OFFSET)):
        raise RuntimeError("Expected independent spray and wind graphs")
    eye = MEL.create_material_expression(master, ue.MaterialExpressionCameraPositionWS)
    MEL.add_custom_input(wind, "EyeCm")
    if not MEL.connect_material_expressions(eye, "", wind, "EyeCm"):
        raise RuntimeError("Cannot connect fir wind fade")
    wind.set_editor_property("code", WIND)
    surface.set_editor_property("code", SURFACE)
    MEL.layout_material_expressions(master)
    errors = MEL.recompile_material(master)
    if errors or not assets.save_loaded_asset(master, False):
        raise RuntimeError(f"Cannot compile or save {name} {errors}")
    return master


def create_needle_sprays():
    """Return MI_NeedleSprays, preserving the forest fir's native overrides."""
    name = "MI_NeedleSprays"
    assets = ue.EditorAssetLibrary
    if assets.does_asset_exist(ROOT + "/" + name):
        return _load(name, ue.MaterialInstanceConstant)
    source = _load("MI_ForestFir", ue.MaterialInstanceConstant)
    master = _master()
    fir = _duplicate(name, source)
    MEL.set_material_instance_parent(fir, master)
    MEL.update_material_instance(fir)
    if not assets.save_loaded_asset(fir, False):
        raise RuntimeError("Cannot save " + name)
    return fir

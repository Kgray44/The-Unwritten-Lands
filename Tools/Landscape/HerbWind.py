"""Add one native herb material. Never change M_Woodland or a mesh slot."""
from hashlib import sha256
import os
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import FootGrass
from WindField import FIELD

ROOT = "/Game/UnwrittenLands/Landscape"
NAME = "M_HerbWind"
PARENT = "M_Woodland"
ORIGINAL = "f8fb9e8ed17642400ed0d670ba7dc0b35c08fde2473d14e64856e4d0d1312af6"
BEND_HASH = "4f4ca6a91711541432541e202f4e99c795864b22b15848ed837a63b1d16fcca2"
LIMIT_CM = 36.
CONTACT_PINS = FootGrass.SCALARS + FootGrass.VECTORS

# Use one force per clump to keep petals attached. The 14 cm half-width
# of the original print can miss an outside stem. Measure against a soft
# root disk for prints only. The correction is strictly less than its
# radius, so the enlarged broad phase cannot cut off a nonzero stamp.
def contact():
    code = FootGrass.CONTACT
    for before, after in (
        ("+ rel - axes[2]*LocalCm.z", ""),
        ("GrassArea.z+40.", "GrassArea.z+max(40.,25.+rootReach)"),
        ("dot(d,d)<625.", "dot(d,d)<(25.+rootReach)*(25.+rootReach)"),
        ("float3 sole=printAxes[printIndex];",
         "d*=1.-rootReach*rsqrt(dot(d,d)+rootReach*rootReach);\n"
         "            float3 sole=printAxes[printIndex];")
    ):
        if code.count(before) != 1:
            raise ValueError("Review changed grass contact projection " + before)
        code = code.replace(before, after)
    return code


BRUSH = contact()

MOTION = """
// 0 rigid, 1 flower/reed/shrub, 2 grass/oat, 3 fern/sorrel.
if (StemClass < .5 || StemClass >= 3.5 || Response <= 0.) return 0.;
float speed = length(Wind.xy);
if (speed < .001 && GrassLegCount < .5 && GrassPrintCount < .5) return 0.;
FDFMatrix plantFrame = GetInstanceToWorldDF(Parameters);
float3x3 axes = (float3x3)plantFrame.M;
float2 centre = plantFrame.M[3].xy + plantFrame.PostTranslation.xy;
float zScale = length(axes[2]);
float spanScale = max(length(axes[0]),length(axes[1]));
if (min(zScale,spanScale) < .001) return 0.;
float3 up = axes[2]/zScale;
bool stem = StemClass < 1.5;
bool blade = !stem && StemClass < 2.5;
float3 bend = 0.;
[branch] if (speed >= .001)
{
    float2 dir = Wind.xy/speed;
    float2 side = float2(-dir.y,dir.x);
    float seconds = Clock + Epoch - .10;
""" + FIELD + """
    // Grass and herbs share the front. The instance has one rhythm and
    // one axis at every LOD, even across the separate florets of a spike.
    float seed = Variation*6.2831853;
    float beat = seconds*(.87+.26*frac(Variation*7.13+.17));
    float rate = stem ? 2.76 : (blade ? 4.74 : 3.61);
    float wave = sin(beat*rate+seed+.81*eddy);
    float sway = sin(beat*(rate*.73)+seed*1.9+.9*wfBank);
    float flick = sin(beat*(rate*1.83)+seed*2.3+.8*ripple);
    float2 lean = dir*(.72+.44*wave+.43*eddy+.21*ripple+.12*flick)
                + side*(.61*sway+.28*ripple+.18*eddy);
    float drive = speed/(11.+.39*speed)*smoothstep(0.,3.,speed);
    float gain = stem ? .245 : (blade ? .38 : .31);
    bend.xy = lean*drive*(.73+.57*saturate(Wind.z)*front)*gain;
}
// Convert the existing centimetre-based contact forcing into a lean.
// Contact remains live in still air. Shore supplies the decaying pressure.
float weight = stem ? .112 : (blade ? .188 : .145);
float rootReach = min(32.,25.*spanScale);
""" + BRUSH + """
bend -= up*dot(bend,up);
float power = dot(bend,bend);
if (power < 1.e-14) return 0.;
// Limit the rise at the outside roots of a vertically compressed tuft.
// Saturate the tilt before rotation, never clip individual moving vertices.
float cap = (stem ? .15 : (blade ? .17 : .14))*min(1.,zScale/spanScale);
bend *= saturate(Response)*cap*rsqrt(cap*cap+power);
float3 tilted = normalize(up+bend);
float3 axis = cross(up,tilted);
// Minimal rotation in world centimetres about the buried root at local
// (0,0,-8). The same affine map applies to all vertices after scaling.
// Rigid lengths and barycentric joins survive nonuniform scale and slopes.
float3 arm = mul(LocalCm.xyz+float3(0.,0.,8.),axes);
float3 first = cross(axis,arm);
return first + cross(axis,first)/(1.+dot(up,tilted));
"""


def validate_driver(code):
    if sha256(code.replace("\r", "").strip().encode()).hexdigest() != BEND_HASH:
        raise RuntimeError("Edited M_Woodland motion, inspect before deriving")


def create(u):
    """One exclusive editor operation under the existing review lease."""
    flags = set(u.SystemLibrary.get_command_line().split())
    signal = os.environ.get("UNWRITTEN_REVIEW_YIELD")
    if not {"-HerbWindAuthor", "-unattended", "-RenderOffscreen"} <= flags or not signal:
        raise RuntimeError("Require an isolated HerbWindAuthor editor lease")
    if Path(signal).exists():
        raise InterruptedError("Yield before material creation")
    assets, edit = u.EditorAssetLibrary, u.MaterialEditingLibrary
    folder = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / "UnwrittenLands/Landscape"
    path = ROOT + "/" + NAME
    original = folder / (PARENT + ".uasset")
    if assets.does_asset_exist(path) or (folder / (NAME + ".uasset")).exists():
        raise FileExistsError(path)
    if sha256(original.read_bytes()).hexdigest() != ORIGINAL:
        raise RuntimeError("Unexpected source asset, preserve for review")
    source = assets.load_asset(ROOT + "/" + PARENT)
    if not isinstance(source, u.Material):
        raise RuntimeError("Original M_Woodland missing")
    prop = u.MaterialProperty.MP_WORLD_POSITION_OFFSET
    old = edit.get_material_property_input_node(source, prop)
    if not isinstance(old, u.MaterialExpressionCustom):
        raise RuntimeError("Original motion node missing")
    validate_driver(old.get_editor_property("code"))
    names = list(edit.get_scalar_parameter_names(source)) + list(edit.get_vector_parameter_names(source))
    FootGrass.check_pins(names, False)
    if "stemclass" in [str(key).casefold() for key in names]:
        raise RuntimeError("StemClass already assigned")
    if Path(signal).exists():
        raise InterruptedError("Yield before duplicating M_Woodland")
    mat = u.AssetToolsHelpers.get_asset_tools().duplicate_asset(NAME, ROOT, source)
    if not isinstance(mat, u.Material) or mat == source or mat.get_path_name() != path+"."+NAME:
        raise RuntimeError("Expected a separate M_HerbWind")
    node = edit.get_material_property_input_node(mat, prop)
    if not node or node == old:
        raise RuntimeError("Expected independent motion")
    mat.set_editor_property("max_world_position_offset_displacement", LIMIT_CM)

    def attach(expr, name, output=""):
        edit.add_custom_input(node, name)
        if not edit.connect_material_expressions(expr, output, node, name):
            raise RuntimeError("Missing connection " + name)

    attach(edit.create_material_expression(mat, u.MaterialExpressionLocalPosition, -1990, 1660), "LocalCm", "XYZ")
    for i, key in enumerate(("StemClass",) + CONTACT_PINS):
        scalar = key == "StemClass" or key in FootGrass.SCALARS
        cls = u.MaterialExpressionScalarParameter if scalar else u.MaterialExpressionVectorParameter
        param = edit.create_material_expression(mat, cls, -1990, 1850+i*160)
        param.set_editor_property("parameter_name", key)
        param.set_editor_property("group", "Herb response" if not i else "Grass contact")
        param.set_editor_property("default_value", 0. if scalar else u.LinearColor(0., 0., 0., 0.))
        attach(param, key)
    node.set_editor_property("code", MOTION)
    FootGrass.check_pins(edit.get_material_expression_input_names(node), True)
    errors = edit.recompile_material(mat)
    if errors or node.get_editor_property("code").replace("\r", "") != MOTION:
        raise RuntimeError(f"Cannot compile {path} {errors}")
    validate_driver(old.get_editor_property("code"))
    if not assets.save_loaded_asset(mat, False) or sha256(original.read_bytes()).hexdigest() != ORIGINAL:
        raise RuntimeError("Check saved material and original bytes")
    u.log(f"LANDSCAPE_HERB native={path} contact_pins={len(CONTACT_PINS)} bound_cm={LIMIT_CM}")
    return mat


if __name__ == "__main__":
    import unreal
    create(unreal)

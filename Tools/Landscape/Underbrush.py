"""Derive one additive native material from the released herb graph."""
from hashlib import sha256
import os
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import HerbWind as base
import FootGrass

NAME = "M_Underbrush"
SOURCE = "ffe2fd5c52762f93d4333de155328ddb37974e83bb2b1f315c94952b7d2e7289"
DRIVER = "c7f7d0ed1a509f51e0b39ad769d45121a7bb08b4305e0fcefd082ce2255dfbf6"
FIELD = "/Game/UnwrittenLands/Verdant/Aesthetica/Litter/T_Litter_Field"
FIELD_HASH = "4d5dff5aaf946ba747cde3bda83e8e430e716bbc7fddee219fcf3b822046467b"

# BrushGrid.xy = island origin cm, z = valid field blend. Never read ground
# colour as shelter. One explicit vertex sample of the live linear deposit
# map at the same texel centres as Litter. No additional simulation.
REGION = """
float damp = saturate(RainLoad);
float cover = 0.;
float2 localM = (centre-BrushGrid.xy)*.01;
[branch] if (BrushGrid.z>0. && all(abs(localM)<=512.))
{
    float4 floorInfo = BrushField.SampleLevel(BrushFieldSampler,(localM*.5+256.5)/513.,0.);
    float litter = smoothstep(.018,.60,floorInfo.r+floorInfo.g);
    cover = litter*(1.-.60*floorInfo.a)*saturate(BrushGrid.z);
}
// A cluster behind a crown still feels the moving bank, but loses the
// sharpest flutter. Rain weighs the fronds more than the woody stems.
float lee = cover*saturate(ShelterResponse);
float load = damp;
"""

# The entire clump rotates about the original buried pivot. Measure one
# projected skirt per clump, common to every LOD. Anchor height rejection at
# the boot's projection on the tangent plane, including on sloping banks.
CONTACT = """
// Reject distant clumps before the footprint math. Maximum crown
// radius 84 cm + shin 18 cm + asymmetric or tilted centre shift 36 cm.
float2 away = centre-GrassArea.xy;
float brushRange = GrassArea.z+138.;
[branch] if ((GrassLegCount>.5 || GrassPrintCount>.5) &&
            (GrassArea.z<=0. || dot(away,away)<brushRange*brushRange))
{
    float3 brushRoot = plantFrame.M[3].xyz + plantFrame.PostTranslation.xyz;
    float2 spread = max(float2(1.,1.),BrushShape.xy)*float2(length(axes[0]),length(axes[1]));
    float crown = clamp(max(spread.x,spread.y),4.,84.);
    float reach = 18.+crown;
    float rootReach = min(32.,crown*(stem ? .32 : .72));
    float printRange = 25.+rootReach;
    // The occupied leaf skirt may not be centred on the stem. Ground
    // marks still belong at the true pivot. Do not move that pivot.
    float2 shift = mul(BrushCentre.xyz,axes).xy;
    shift *= 36.*rsqrt(max(36.*36.,dot(shift,shift)));
    float3 legPoints[8]=LEGS;
    float3 legAxes[8]=LEG_AXES;
    float3 prints[8]=PRINTS;
    float3 printAxes[8]=PRINT_AXES;
    float2 pressed = 0.;
    float pressure = 0.;
    float give = clamp(stem ? BrushYield.x : (blade ? BrushYield.y : BrushYield.z),.45,1.50);
    float tall = smoothstep(26.,96.,BrushShape.z*zScale);
    float2 axisX = axes[0].xy/max(.001,length(axes[0]));
    float2 axisY = axes[1].xy/max(.001,length(axes[1]));
    [loop] for (int legIndex=0; legIndex<min(8,(int)GrassLegCount); ++legIndex)
    {
        float3 legPoint = legPoints[legIndex];
        float2 baseDelta = brushRoot.xy-legPoint.xy;
        float2 d = baseDelta+shift;
        float d2 = dot(d,d);
        [branch] if (d2<reach*reach)
        {
            float3 travel = legAxes[legIndex];
            float gap = abs(dot(float3(baseDelta,brushRoot.z-travel.z),up));
            float2 unitD = d*rsqrt(max(d2,1.));
            float2 radial = float2(dot(unitD,axisX),dot(unitD,axisY))*spread;
            float radius = clamp(length(radial),4.,crown);
            float inner = 4.+.29*radius;
            float outer = 18.+radius;
            float gain = saturate(legPoint.z)*(1.-smoothstep(inner*inner,outer*outer,d2))
                       *(1.-smoothstep(12.,34.,gap));
            float2 side = d-travel.xy*dot(d,travel.xy);
            float2 part = side*rsqrt(dot(side,side)+25.);
            // Move the fringe away from the passing shin. At the centre
            // the boot pushes mainly forward rather than choosing a side.
            float carry = blade ? 1.55 : (stem ? 1.12-.34*tall : .86);
            pressed += gain*((blade ? give : 1.)*carry*travel.xy+(stem ? 2.5 : 3.45)*(blade ? 1. : give)*part);
            pressure += gain;
        }
    }
    // A lingering sole affects only the base. A bush can be brushed at
    // its outer crown without its entire footprint staying flattened.
    [loop] for (int printIndex=0; printIndex<min(8,(int)GrassPrintCount); ++printIndex)
    {
        float3 stamp = prints[printIndex];
        float2 d = brushRoot.xy-stamp.xy;
        float d2 = dot(d,d);
        [branch] if (d2<printRange*printRange)
        {
            float3 sole = printAxes[printIndex];
            float gap = abs(dot(float3(d,brushRoot.z-sole.z),up));
            float2 offset = d*(1.-rootReach*rsqrt(d2+rootReach*rootReach));
            float along = dot(offset,sole.xy);
            float across = dot(offset,float2(-sole.y,sole.x));
            float ellipse = along*along/625.+across*across/196.;
            float mark = saturate(stamp.z);
            // Use Shore's release clock. Woody stems spring back first.
            float memory = stem ? lerp(mark,mark*mark,.8*tall) :
                           mark*(1.+.55*load*(1.-mark));
            float gain = memory*(1.-smoothstep(.11,1.,ellipse))*(1.-smoothstep(11.,28.,gap));
            float2 side = d-sole.xy*dot(d,sole.xy);
            float2 part = side*rsqrt(dot(side,side)+49.);
            pressed += gain*((stem ? 1.65 : 3.85)*sole.xy+(blade ? .85 : 1.70)*part);
            pressure += gain;
        }
    }
    float weight = stem ? .115 : (blade ? .185 : .168);
    bend *= 1.-.94*saturate(pressure);
    bend.xy += pressed*(weight/max(1.,pressure));
}
"""


def derive():
    if sha256(base.MOTION.encode()).hexdigest() != DRIVER:
        raise ValueError("Review changed M_HerbWind source before deriving")
    before = base.MOTION[:base.MOTION.index("float3 bend =")]
    wind = base.MOTION[len(before):base.MOTION.index("// Convert the existing")]
    wind = wind.replace(".12*flick", ".12*flick*(1.-lee)").replace(
        "*gain;", "*gain*(1.-lee)*(1.-load*(stem ? .09 : (blade ? .19 : .26)));")
    after = base.MOTION[base.MOTION.index("bend -= up*dot(bend,up);"):]
    contact = CONTACT
    for kind in ("Leg", "Print"):
        for suffix, tag in (("", "S"), ("Dir", "_AXES")):
            prefix = "Grass"+kind+suffix
            names = [f"{prefix}{i}" for i in range(8)]
            if not set(names) <= set(FootGrass.VECTORS):
                raise ValueError(prefix)
            contact = contact.replace(kind.upper()+tag, "{"+",".join(k+".rgb" for k in names)+"}")
    return before+REGION+wind+contact+after


MOTION = derive()


def create(u):
    flags = set(u.SystemLibrary.get_command_line().split())
    signal = os.environ.get("UNWRITTEN_REVIEW_YIELD")
    if not {"-UnderbrushAuthor", "-unattended", "-RenderOffscreen"} <= flags or not signal:
        raise RuntimeError("Require the isolated UnderbrushAuthor lease")
    assets, edit = u.EditorAssetLibrary, u.MaterialEditingLibrary
    content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    path = base.ROOT+"/"+NAME
    parent = base.ROOT+"/"+base.NAME

    def file(asset):
        return content/(asset.removeprefix("/Game/")+".uasset")

    def preserve():
        for asset, digest in ((parent, SOURCE), (FIELD, FIELD_HASH)):
            if sha256(file(asset).read_bytes()).hexdigest() != digest:
                raise ValueError("Review modified "+asset)

    def guard():
        if Path(signal).exists():
            raise InterruptedError("Yield before authoring")
        if assets.does_asset_exist(path) or file(path).exists():
            raise FileExistsError(path)

    guard()
    preserve()
    src = assets.load_asset(parent)
    tex = assets.load_asset(FIELD)
    if not isinstance(src, u.Material) or not isinstance(tex, u.Texture2D) or tex.get_editor_property("srgb"):
        raise RuntimeError("Expected original graph and linear field")
    prop = u.MaterialProperty.MP_WORLD_POSITION_OFFSET
    original = edit.get_material_property_input_node(src, prop)
    if original.get_editor_property("code").replace("\r", "") != base.MOTION:
        raise RuntimeError("Edited motion")
    guard()
    mat = u.AssetToolsHelpers.get_asset_tools().duplicate_asset(NAME, base.ROOT, src)
    if not isinstance(mat, u.Material) or mat == src or mat.get_path_name() != path+"."+NAME:
        raise RuntimeError("Unexpected asset")
    node = edit.get_material_property_input_node(mat, prop)
    if not node or node == original:
        raise RuntimeError("Expected independent graph")
    for i, key in enumerate(("BrushShape", "BrushCentre", "BrushGrid", "BrushYield", "BrushField", "RainLoad", "ShelterResponse")):
        cls = (u.MaterialExpressionTextureObjectParameter if key == "BrushField" else
               u.MaterialExpressionVectorParameter if i < 4 else u.MaterialExpressionScalarParameter)
        arg = edit.create_material_expression(mat, cls, -2460, 1900+i*215)
        arg.set_editor_property("parameter_name", key)
        arg.set_editor_property("group", "Underbrush")
        if key == "BrushField":
            arg.set_editor_property("texture", tex)
            arg.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        elif i < 4:
            v = 1. if key == "BrushYield" else 0.
            arg.set_editor_property("default_value", u.LinearColor(v, v, v, 0.))
            if key in ("BrushShape", "BrushCentre"):
                arg.set_editor_property("use_custom_primitive_data", True)
                arg.set_editor_property("primitive_data_index", 4*i)
        else:
            arg.set_editor_property("default_value", .61 if key == "ShelterResponse" else 0.)
        edit.add_custom_input(node, key)
        if not edit.connect_material_expressions(arg, "", node, key):
            raise RuntimeError(key)
    node.set_editor_property("code", MOTION)
    FootGrass.check_pins(edit.get_material_expression_input_names(node), True)
    errors = edit.recompile_material(mat)
    if errors or node.get_editor_property("code").replace("\r", "") != MOTION or \
            mat.get_editor_property("max_world_position_offset_displacement") != base.LIMIT_CM:
        raise RuntimeError(f"Invalid derived graph {errors}")
    if not assets.save_loaded_asset(mat, False):
        raise RuntimeError("Unable to save "+path)
    preserve()
    u.log(f"UNDERBRUSH native={path} pins={len(base.CONTACT_PINS)} bound_cm={base.LIMIT_CM}")
    return mat


if __name__ == "__main__":
    import unreal
    create(unreal)

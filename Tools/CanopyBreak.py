"""Derive native foliage materials with irregular loading and recovery."""
import unreal as ue

from CoastMaterials import MEL, ROOT
from Gale import AIR, GRASS, FIR
from WildCanopy import _load, _duplicate, _motion as wild_motion
from WindField import FIELD


ROOT_FRAME = """
// Use the absolute origin in the UE instance matrix. Reconstructing it by
// subtracting two interpolated positions can put twig vertices in different
// hash cells. The same root and Instance Random feed all three mesh LODs.
FDFMatrix plantFrame = GetInstanceToWorldDF(Parameters);
float3x3 axes = (float3x3)plantFrame.M;
float3 rel = mul(LocalCm.xyz,axes);
float zScale = length(axes[2]);
float2 centre = plantFrame.M[3].xy + plantFrame.PostTranslation.xy;
uint2 rootCell = asuint((int2)floor(centre*.1+.5));
uint key = rootCell.x*0x8da6b343u ^ rootCell.y*0xd8163841u ^ uint(PlantSeed*65535.);
key = (key^(key>>16u))*0x7feb352du;
key = (key^(key>>15u))*0x846ca68bu;
key ^= key>>16u;
float4 traits = float4((key >> uint4(0,8,16,24)) & 255u)/255.;
float seconds = ClockSeconds + TimeOffset - LAG;
"""

TREE_TIMING = """
// The stem gets a single bend. The continuous local coordinate keeps the
// needle bases and branch joints together without a hard sector boundary.
float2 arm = rel.xy*rsqrt(dot(rel.xy,rel.xy)+2025.);
float face = dot(arm,dir);
float flank = dot(arm,side);
float shape = sin(dot(LocalCm.xyz,float3(.009,-.006,.013))+6.28*traits.w);
float shelter = saturate(.46-.39*face+.18*shape+.26*h);
float2 localDelay = float2(.44*face-.27*flank+.48*shape-.32*h,
                           .83*face+.49*flank-.69*shape+.51*h);
float4 rates = float4(.91,1.17,2.56,5.86);
"""

GRASS_TIMING = """
float face = dot(rel.xy,dir)*.013;
float flank = dot(rel.xy,side)*.014;
float shape = sin(dot(LocalCm.xy,float2(.042,-.056))+6.28*traits.w);
float shelter = saturate(.52-.36*face+.23*shape);
float2 localDelay = float2(.52*face+.27*flank+.34*shape,
                           .86*face-.58*flank-.48*shape);
float4 rates = float4(1.89,2.58,4.35,8.83);
"""

PRESSURE = """
// Two plant-wide channels plus independent branch and tip events.
// Local lag and rate never scale elapsed time by a changing gust. The
// knots on either side of every transition agree even on a reversal.
float gust = front*saturate(GustStrength);
float load = drive*(.69+.66*gust)*(.77+.45*traits.z);
float4 rate = rates*(.67+.66*traits.ywxz);
float4 clockAt = seconds*rate + traits*13.71 - float4(0.,0.,localDelay);
uint4 cell = asuint((int4)floor(clockAt));
uint4 base = key ^ uint4(0xc683ae11u,0x71b459a7u,0x85536badu,0x19630e25u);
uint4 a = base ^ (cell*0x9e3779b9u);
uint4 b = base ^ ((cell+1u)*0x9e3779b9u);
a = (a^(a>>16u))*0x7feb352du;
b = (b^(b>>16u))*0x7feb352du;
a = (a^(a>>15u))*0x846ca68bu;
b = (b^(b>>15u))*0x846ca68bu;
float4 fromValue = float4(a>>8u)*(1./8388608.)-1.;
float4 toValue = float4(b>>8u)*(1./8388608.)-1.;
// Quick catch and a longer trailing release. A soft reversal varies
// with the height of each impulse, without a repeating sinusoid.
float4 f = frac(clockAt);
float4 bias = clamp((toValue-fromValue)*.68,-.76,.76);
f += bias*f*(1.-f);
float4 motion = lerp(fromValue,toValue,f*f*(3.-2.*f));
"""

BRANCHES = """
float roll = .84*motion.x + .39*eddy;
float sway = .89*motion.y + .38*eddy + .28*(traits.w-.5);
float2 crown = dir*(.87+.73*roll) + side*(.62*sway);
float bendProfile = h*h*(1.+(.47-.94*traits.x)*(1.-h));
float2 stem = crown*bendProfile*clamp(CrownCm,0.,150.);

// Windward sprays open and lift. A crosswind also twists the outermost
// boughs about the stem, changing the silhouette independently on each side.
float catchAir = .86*motion.z+.43*ripple+.23*eddy;
float tip = motion.w*Flutter*(.61+.47*gust+.32*shelter);
float reach = bough*clamp(BoughCm,0.,60.)*(.45+.71*shelter);
float2 twist = float2(-arm.y,arm.x)*(.38*motion.y+.26*catchAir);
float2 limb = dir*(.79+.69*catchAir+.23*tip)
            + side*(.21*sway+.32*tip+.34*shape*catchAir) + twist;
float lift = reach*(.51*catchAir+.26*tip-.18*face+.16*flank*sway) - .058*length(stem);
float gain = load*clamp(BendCm/8.,0.,2.)*zScale;
float3 offset = float3(stem+limb*reach,lift)*gain;

// Persistent growth in mesh space. Follow SM_Fir's curved leader and vary
// reach and pitch smoothly across each tier. Wood and needles at a joint
// see the same warp, including in still air and across LOD changes.
float leader = saturate((LocalCm.z-390.)/610.);
float2 radial = LocalCm.xy-float2(3.,-2.)-float2(26.,-11.)*leader*leader;
float radius = length(radial);
float freeArm = smoothstep(24.,74.,radius)*smoothstep(50.,143.,LocalCm.z);
float level = sin(LocalCm.z*(.011+.008*traits.z)+6.283185*traits.x);
float2 growth = radial*(.105*shape+.063*level)
              + float2(-radial.y,radial.x)*(.07*level);
float droop = dot(radial,float2(level,shape))*.092 + radius*(.074*traits.y-.065);
float2 lean = (traits.zy-.5)*62.*h*h;
offset += mul(float3(lean+growth*freeArm,droop*freeArm),axes);
return offset*min(1.,235./max(length(offset),.001));
"""

BLADES = """
float rush = .65*eddy+.64*motion.x+.45*motion.z;
float swing = .71*motion.y+.49*ripple+.43*motion.z*shape;
float flick = motion.w*Flutter*(.62+.54*gust+.29*shelter);
float2 lean = (dir*(1.12+.63*rush+.22*flick)+side*(.69*swing+.23*flick))
              * (.68+.59*shelter);
"""


def _motion(tree):
    code = AIR[:AIR.index("float3x3 axes")] + ROOT_FRAME.replace("LAG", ".65" if tree else ".10")
    if tree:
        weights = FIR[:FIR.index("float roll =")]
        return code + FIELD + weights + TREE_TIMING + PRESSURE + BRANCHES
    weights = GRASS[:GRASS.index("float tuft =")]
    return code + FIELD + weights + GRASS_TIMING + PRESSURE + BLADES + GRASS[GRASS.index("// Bend along"):]


def _derive(tree):
    suffix = "Fir" if tree else "Grass"
    name = "M_Canopy" + suffix
    assets = ue.EditorAssetLibrary
    if assets.does_asset_exist(ROOT + "/" + name):
        return _load(name, ue.Material)
    source = _load("M_Wild" + suffix, ue.Material)
    prop = ue.MaterialProperty.MP_WORLD_POSITION_OFFSET
    old = MEL.get_material_property_input_node(source, prop)
    if (not isinstance(old, ue.MaterialExpressionCustom) or
            old.get_editor_property("code").replace("\r\n", "\n").strip() != wild_motion(tree).strip()):
        raise RuntimeError("Review edited WildCanopy motion for " + suffix)
    code = _motion(tree)
    result = _duplicate(name, source)
    node = MEL.get_material_property_input_node(result, prop)
    if not node or node == old:
        raise RuntimeError("Expected an independent motion graph")
    node.set_editor_property("code", code)
    errors = MEL.recompile_material(result)
    if errors or not assets.save_loaded_asset(result, False):
        raise RuntimeError(f"Cannot compile or save {name} {errors}")
    return result


def create_canopy_break():
    """Return M_CanopyGrass and MI_CanopyFir with WildFir's surface overrides."""
    grass = _derive(False)
    name = "MI_CanopyFir"
    assets = ue.EditorAssetLibrary
    if assets.does_asset_exist(ROOT + "/" + name):
        return grass, _load(name, ue.MaterialInstanceConstant)
    source = _load("MI_WildFir", ue.MaterialInstanceConstant)
    parent = _derive(True)
    fir = _duplicate(name, source)
    MEL.set_material_instance_parent(fir, parent)
    MEL.update_material_instance(fir)
    if not assets.save_loaded_asset(fir, False):
        raise RuntimeError("Cannot save " + name)
    return grass, fir

"""Optional native surfaces for SM_Fir and SM_Marram. Preserve Canopy motion."""
import unreal as ue

from CoastMaterials import MEL, ROOT
from Needles import NEEDLES
from WildCanopy import _duplicate, _load


# SM_Fir packs bark and needles in one section. UV0 wraps the woody axis
# once around U and follows the central twig for each needle spray. Use
# the undeformed position for stable variation between neighboring twigs.
FIR = """
float2 footprint = fwidth(SprayUV);
float3 rest = RestCm.xyz*.01;
float growth = sin(dot(rest,float3(2.37,-3.91,2.68))+Variation*6.28);
float u = SprayUV.x;
float t = SprayUV.y;
float3 light = Tint.rgb*(.86+.27*Variation);
float3 pigment = 0.;
CanopyCoverage = 1.;
BackScatter = 0.;
FiberNormal = float3(0.,0.,1.);
[branch] if (Palette.g > Palette.r)
{
    float x = u-.5;
    float r = abs(x);
    float signX = step(0.,x);
    float envelope = saturate(4.*t*(1.-t));
    float axis = saturate(1.28-44.*r);
    float seed = .68*growth+.52*signX+Variation;
    float bend = sin(t*16.3+seed*4.4);
    float spine = t-r*(.54+.14*bend);
    float cluster = sin(32.*spine+seed*7.3+.93*bend);
    float shape = .024+envelope*(.235+.043*growth+.052*cluster+.027*bend);
    // Separate tufts early. As single needles become subpixel, retain a
    // tapered outer silhouette instead of filling the whole triangle.
    float area = footprint.y*1.2+footprint.x;
    float fine = 1.-smoothstep(.013,.046,area);
    float group = 1.-smoothstep(.060,.22,area);
    float outline = lerp(.047+.203*envelope,shape,group)*clamp(SprayWidth,.6,1.5);
    float edge = (outline-r)*5.;
    float phase = spine*(20.+2.3*Variation)+seed+.39*cluster;
    float row = floor(phase);
    float2 jitter = frac((row+17.*Variation+9.*signX)*float2(.1031,.1739));
    jitter = frac((jitter+33.33)*jitter*float2(3.17,1.73));
    float vein = abs(frac(phase)-.5+.23*(jitter.x-.5));
    float needle = NeedleDensity+.085+.19*(jitter.y-.5)-.21*saturate(4.*r)-vein;
    float gaps = lerp(.36,needle,fine);
    CanopyCoverage = saturate(.5+min(edge,gaps)+axis);
    float fiber = 1.+fine*(.21-.81*vein+.26*(jitter.y-.5));
    float shade = (.80+.31*t+.12*growth+.088*cluster*group)*fiber;
    float3 newGrowth = lerp(float3(.76,.89,.97),float3(1.24,1.10,.77),
                            smoothstep(.15,1.18,t+.25*growth));
    float stem = axis*group;
    pigment = Palette.rgb*shade*lerp(newGrowth,float3(1.23,.60,.39),stem);
    BackScatter = saturate(pigment*light*float3(1.17,1.03,.73)
                          *saturate(NeedleTransmission)*(1.-stem));
    FiberNormal = normalize(float3(.21*x*group,.16*(.5-jitter.x)*fine,1.));
}
else
{
    // Seamed trunk cylinders need integral repeats around U. Stagger
    // elongated bark plates and vary the depth of their broken seams.
    float2 at = float2(u*16.,t*3.9)+float2(.42*growth,.53*growth+Variation*13.);
    float2 cell = floor(at);
    float2 f = frac(at);
    float2 w = f*f*(3.-2.*f);
    uint4 ix = (asuint(int(cell.x))+uint4(0,1,0,1)) & 15u;
    uint4 iy = asuint(int(cell.y))+uint4(0,0,1,1);
    uint4 hash = ix*0x8da6b343u ^ iy*0xd8163841u ^ 0x71c59a0du;
    hash = (hash^(hash>>16u))*0x7feb352du;
    hash = (hash^(hash>>15u))*0x846ca68bu;
    float4 corners = float4(hash>>8u)/16777216.;
    float2 row = lerp(corners.xz,corners.yw,w.x);
    float plate = lerp(row.x,row.y,w.y);
    float ridge = frac(u*27.+1.47*plate+.29*sin(t*17.+growth*2.)+.31*growth)-.5;
    float split = frac(t*8.1+plate*1.21+.24*growth)-.5;
    float sharp = 1.-smoothstep(.21,.88,footprint.x*27.+footprint.y*8.);
    float cut = 1.-smoothstep(.024,.158,abs(ridge));
    float shelf = (1.-smoothstep(.012,.09,abs(split)))*smoothstep(.28,.64,plate);
    float pores = abs(frac(ridge*3.+split*.38)-.5)-.25;
    float relief = sharp*saturate(BarkContrast);
    float value = 1.+relief*(.13-.58*cut-.35*shelf+.52*pores*sharp+.49*(plate-.5));
    float silver = smoothstep(.49,.89,plate+.13*growth)*sharp;
    pigment = Palette.rgb*value*lerp(float3(.73,.79,.78),float3(.94,1.14,1.22),silver);
    FiberNormal = normalize(float3(-ridge*(1.-smoothstep(.04,.23,abs(ridge)))*3.6*relief,
                                   .25*shelf*relief,1.));
}
return saturate(pigment*light);
"""


GRASS = """
float2 footprint = fwidth(LeafUV);
float t = saturate(LeafUV.y);
float x = LeafUV.x-.5;
float3 p = RestCm.xyz*.01;
float clump = sin(dot(p,float3(3.8,5.1,1.9))+Variation*5.);
float age = saturate(.34+.28*clump+.56*(Variation-.5)+.44*t);
float fine = 1.-smoothstep(.08,.51,footprint.x);
float rib = (1.-smoothstep(.015,.088,abs(x)))*fine;
float veins = cos(x*39.+.55*clump+t*2.6)*(1.-smoothstep(.04,.16,footprint.x));
// Bleached margins and sparse rust spots follow UV0 as the blade bends.
float margin = smoothstep(.31,.5,abs(x))*fine;
float2 spotUV = float2(x*1.64+t*.27,t*13.2)+clump*1.4;
float2 key = floor(spotUV);
float hash = frac(dot(key,float2(.217,.623))+.34*Variation);
float2 nearSpot = frac(spotUV)-float2(.25+.48*hash,.57);
float spots = (1.-smoothstep(.004,.047,dot(nearSpot,nearSpot)))
              *smoothstep(.72,.93,hash)*(1.-smoothstep(.019,.067,footprint.y))*fine;
float dry = saturate((smoothstep(.48,1.,age)*.56+.28*margin+.22*t*t)*LeafWear);
float3 hue = lerp(float3(.86,1.08,1.16),float3(1.53,1.01,.67),dry);
float3 leaf = Palette.rgb*Tint.rgb*hue*(.89+.29*Variation+.12*clump+.23*rib+.12*veins);
leaf *= lerp(float3(1.,1.,1.),float3(.74,.35,.19),saturate(spots*LeafWear));
BackScatter = saturate(leaf*float3(1.26,1.04,.69)*saturate(GrassTransmission)
                       *(.48+.52*t)*(1.-.47*rib));
FiberNormal = normalize(float3(.53*x*fine+.044*veins,.045*fine,1.));
return saturate(leaf);
"""


def _derive(tree):
    assets = ue.EditorAssetLibrary
    name = "M_ForestFir" if tree else "M_FieldGrass"
    if assets.does_asset_exist(ROOT + "/" + name):
        return _load(name, ue.Material)
    source = _load("M_CanopyFir" if tree else "M_CanopyGrass", ue.Material)
    prop = ue.MaterialProperty
    get = MEL.get_material_property_input_node
    base = get(source, prop.MP_BASE_COLOR)
    if not isinstance(base, ue.MaterialExpressionCustom):
        raise RuntimeError("Review source palette for " + name)
    code = base.get_editor_property("code").replace("\r\n", "\n").strip()
    if (tree and code != NEEDLES.strip()) or (not tree and "0.85+0.29*Variation+0.12*grain" not in code):
        raise RuntimeError("Review edited canopy surface for " + name)
    material = _duplicate(name, source)
    surface = get(material, prop.MP_BASE_COLOR)
    if not surface or surface == base:
        raise RuntimeError("Expected an independent foliage graph")

    def attach(key, node):
        MEL.add_custom_input(surface, key)
        if not MEL.connect_material_expressions(node, "", surface, key):
            raise RuntimeError("Cannot connect " + key)

    rest = MEL.create_material_expression(material, ue.MaterialExpressionWorldPosition)
    rest.set_editor_property("world_position_shader_offset",
                             ue.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    attach("RestCm", rest)
    knobs = (("SprayWidth", 1.),) if tree else (("GrassTransmission", .62), ("LeafWear", .83))
    for key, value in knobs:
        param = MEL.create_material_expression(material, ue.MaterialExpressionScalarParameter)
        param.set_editor_property("parameter_name", key)
        param.set_editor_property("default_value", value)
        param.set_editor_property("group", "Forest")
        attach(key, param)
    if not tree:
        attach("LeafUV", MEL.create_material_expression(material, ue.MaterialExpressionTextureCoordinate))
        material.set_editor_property("two_sided", True)
        material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        MEL.add_custom_output(surface, "BackScatter", ue.CustomMaterialOutputType.CMOT_FLOAT3)
    MEL.add_custom_output(surface, "FiberNormal", ue.CustomMaterialOutputType.CMOT_FLOAT3)
    surface.set_editor_property("code", FIR if tree else GRASS)
    for key, target in (("BackScatter", prop.MP_SUBSURFACE_COLOR), ("FiberNormal", prop.MP_NORMAL)):
        if get(material, target) != surface and not MEL.connect_material_property(surface, key, target):
            raise RuntimeError("Cannot connect " + key)
    if tree and get(material, prop.MP_OPACITY_MASK) != surface:
        raise RuntimeError("Fir mask disconnected")
    motion = prop.MP_WORLD_POSITION_OFFSET
    if get(source, motion).get_editor_property("code") != get(material, motion).get_editor_property("code"):
        raise RuntimeError("Unexpected canopy motion change")
    MEL.layout_material_expressions(material)
    errors = MEL.recompile_material(material)
    if errors or not assets.save_loaded_asset(material, False):
        raise RuntimeError(f"Cannot compile or save {name} {errors}")
    return material


def create_forest_detail():
    """Return M_FieldGrass and MI_ForestFir with the current fir overrides."""
    grass = _derive(False)
    name = "MI_ForestFir"
    assets = ue.EditorAssetLibrary
    if assets.does_asset_exist(ROOT + "/" + name):
        return grass, _load(name, ue.MaterialInstanceConstant)
    source = _load("MI_CanopyFir", ue.MaterialInstanceConstant)
    parent = _derive(True)
    fir = _duplicate(name, source)
    MEL.set_material_instance_parent(fir, parent)
    MEL.update_material_instance(fir)
    if not assets.save_loaded_asset(fir, False):
        raise RuntimeError("Cannot save " + name)
    return grass, fir

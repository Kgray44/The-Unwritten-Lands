"""Add relief to independent copies of the two active Windward graphs.

No authoring or Unreal imports at module scope. Offline tests exercise exactly
the source that the editor receives, including the existing rain and boot work.
"""
from hashlib import sha256

# Immutable 104 shader bodies after the FootSoil change. A material containing
# other changes first needs review. Never recreate from a stock master on drift.
ORIGINALS = {
    "Gneiss": ("StoneDetail", "d03aa47caa786a86d839f9d4019523678f574478e88c2f4c85a0dc3101dd9152"),
    "Duff": ("StreamDeposits", "b488df92a96ad5a9fd8f84f4cde4379b60adb4fc8264587005739b98f6731e01"),
}
PARAMS = {"TileCm": 128., "SurfaceMix": 1., "ReliefGain": .92}
CHANNELS = ("Base", "Normal", "ORH")

# World projection uses centimetres, independent of mesh scaling. The inherited
# local contact and mineral masks still follow the fitted stone. Project each
# sampled slope into the surface, not three copies of a tangent-space normal.
STONE = """
float3 vaUVW = PositionCm.xyz / max(TileCm, 1.) + Variation*float3(.37,.83,.51);
float3 vaWeight = n*n;
vaWeight *= vaWeight;
vaWeight /= max(1.e-4, vaWeight.x+vaWeight.y+vaWeight.z);
float3 vaBase = 0.;
float3 vaPack = 0.;
float3 vaSlope = 0.;
"""
for axis, plane, offset, slopes in (
    ("x", "yz", ".31,.51", "0.,vaN.x,vaN.y"),
    ("y", "xz", ".78,.13", "vaN.x,0.,vaN.y"),
    ("z", "xy", ".11,.64", "vaN.x,vaN.y,0."),
):
    STONE += """
{
    float2 vaCoord = vaUVW.PLANE + float2(OFFSET);
    float vaW = vaWeight.AXIS;
    vaBase += Texture2DSample(VaBaseMap, VaBaseMapSampler, vaCoord).rgb * vaW;
    vaPack += Texture2DSample(VaORHMap, VaORHMapSampler, vaCoord).rgb * vaW;
    float3 vaN = UnpackNormalMap(Texture2DSample(VaNormalMap, VaNormalMapSampler, vaCoord)).xyz;
    vaSlope += float3(SLOPE) * (vaW / max(.5, vaN.z));
}
""".replace("PLANE", plane).replace("AXIS", axis).replace("OFFSET", offset).replace("SLOPE", slopes)

STONE += """
// Mips filter colour and the ORH channels. Only fine normal relief fades
// with footprint, keeping the material identity fixed across a camera switch.
float vaAmount = saturate(SurfaceMix);
float vaReach = 1.-smoothstep(.025,.13,footprint);
float vaRecess = saturate(.58 + 1.9*(.5-vaPack.b) + .15*field.x);
float vaGrowth = moss * smoothstep(.23,.82,vaRecess+.43*field.z+.22*grit);
float3 vaMineral = vaBase*(.90+.18*Variation)*lerp(float3(1.,1.,1.),mineral,.24);
vaMineral = lerp(vaMineral, float3(.32,.30,.26), .47*quartz);
vaMineral *= 1.-.53*split;
vaMineral = lerp(vaMineral, float3(.057,.039,.025)*(.78+vaBase.g*2.1), .69*mud);
vaMineral = lerp(vaMineral, (.57+.48*vaRecess)*vaBase*float3(.64,.88,.41), vaGrowth);
base = lerp(base, vaMineral, vaAmount);
float vaFilm = saturate(damp*(.72+.52*vaRecess));
float vaRough = vaPack.g + .065*vaGrowth + .058*split - .32*vaFilm;
SurfaceRough = lerp(SurfaceRough,clamp(vaRough,.23,.97),vaAmount);
vaSlope -= n*dot(vaSlope,n);
float vaStrength = vaAmount*vaReach*clamp(ReliefGain,0.,2.)*clamp(StoneRelief,0.,2.);
SurfaceNormal = normalize(SurfaceNormal + vaSlope*vaStrength*(1.-.21*vaFilm));
SurfaceAO = lerp(1.,vaPack.r,vaAmount);
"""

# Preserve the inherited sediment/shore controls, film, footprint history and
# fine wet-sand detail. The dry layer goes under the existing absorption pass.
FLOOR = """
// Rotate off the terrain axes. Shift phase smoothly with metre-scale fields,
// never camera position, a repeating cell hash or the texture's own height.
float2 vaAxis = float2(.8,.6), vaCross = float2(-.6,.8);
float2 vaUV = float2(dot(p.xy,vaAxis),dot(p.xy,vaCross))*(100./max(1.,TileCm));
vaUV += float2(.12*field.x+.027*field.y,.081*field.y-.066*field.x);
float3 vaBase = Texture2DSample(VaBaseMap,VaBaseMapSampler,vaUV).rgb;
float3 vaPack = Texture2DSample(VaORHMap,VaORHMapSampler,vaUV).rgb;
float3 vaN = UnpackNormalMap(Texture2DSample(VaNormalMap,VaNormalMapSampler,vaUV)).xyz;
float vaReach = 1.-smoothstep(.021,.104,footprint);
float vaAmount = saturate(SurfaceMix)*saturate(turf)*strength;
float vaHigh = vaPack.b-.5;
float vaGreen = smoothstep(.12,.86, .52+soilBand+.24*green-.56*humus+1.80*vaHigh);
float3 vaMoss = float3(.70,.89,.40) * (.079+.068*green);
float vaMineral = smoothstep(.125,.22,vaBase.b);
float vaCover = vaGreen*(1.-.88*vaMineral);
float3 vaFloor = lerp(vaBase,vaMoss*clamp(.40+vaBase.r*6.4,.41,1.7),.87*vaCover);
base = lerp(base,vaFloor,vaAmount);
shade = lerp(shade,clamp(1.+.22*field.x+.12*field.y+.08*grain,.76,1.22),vaAmount);
rough = lerp(rough,vaPack.g+.037*vaCover,vaAmount);
float2 vaTilt = (vaAxis*vaN.x+vaCross*vaN.y)/max(.52,vaN.z);
slope = lerp(slope,.45*slope-3.1*vaTilt*clamp(ReliefGain,0.,2.),vaAmount*vaReach);
SurfaceAO = lerp(1.,vaPack.r,vaAmount);
"""


def replace_once(source, key, value):
    if source.count(key) != 1:
        raise ValueError("Review source graph near " + key)
    return source.replace(key, value)


def derive(kind, code):
    code = code.replace("\r", "")
    if sha256(code.encode()).hexdigest() != ORIGINALS[kind][1]:
        raise ValueError("Unreviewed shader change in " + kind)
    if kind == "Gneiss":
        key = "return saturate(base*Tint.rgb"
        return replace_once(code, key, STONE + key)
    key = "float reservoir = saturate(GroundWetness);"
    code = replace_once(code, key, FLOOR + key)
    return replace_once(code, ".27*ridge);", ".27*ridge - vaAmount*1.52*vaHigh);")


# F2 is an optional second ground master. Keep F1 materials usable alone.
# UV1 owns channel weight and static water contact. Rain is the inherited
# integrated reservoir. Derivatives are evaluated before divergent control.
SHINGLE = """
float2 vbAlong = float2(.96,-.28), vbAcross = float2(.28,.96);
float2 vbUV = float2(dot(p.xy,vbAlong),dot(p.xy,vbAcross))*(100./max(1.,ShingleCm));
vbUV += float2(.137*field.x+.042*field.y, .118*field.x-.031*field.y);
float2 vbDX = ddx(vbUV), vbDY = ddy(vbUV);
float vbBar = smoothstep(-.25,.27,.72*field.x-.53*field.y+.24*field.z);
float vbShore = saturate(ShoreMix)*sandMask*vbBar;
float vbZone = saturate(PebbleMix)*strength*max(gravel,vbShore);
[branch] if (vbZone>0.)
{
    float3 vbPack = VbORHMap.SampleGrad(VbORHMapSampler,vbUV,vbDX,vbDY).rgb;
    float3 vbBase = VbBaseMap.SampleGrad(VbBaseMapSampler,vbUV,vbDX,vbDY).rgb;
    float3 vbN = UnpackNormalMap(VbNormalMap.SampleGrad(VbNormalMapSampler,vbUV,vbDX,vbDY)).xyz;
    // Expose high chips first at a transition. No raised waterline or dry
    // pebbles on turf. A polished crown holds less film than its surroundings.
    float vbHigh = saturate(.22+2.55*(vbPack.b-.5));
    float vbPatch = lerp(.67,.95,vbBar);
    float vbMix = saturate(vbZone*(vbPatch+(.88*vbHigh-.21)*(1.-vbZone)));
    float vbWet = max(max(soak*gravel,damp),absorption);
    float vbFilm = saturate(vbWet*(1.12-.29*vbHigh));
    float vbDry = clamp(vbPack.g+.033*field.y,.41,.94);
    float vbSheen = saturate(WetGloss)*vbFilm*(.76+.21*film);
    base = lerp(base,vbBase,vbMix);
    shade = lerp(shade,(1.+.12*grain)*(1.-saturate(WetDarkening)*vbFilm),vbMix);
    rough = lerp(rough,max(.24,vbDry-vbSheen),vbMix);
    float2 vbTilt = (vbAlong*vbN.x+vbAcross*vbN.y)/max(.55,vbN.z);
    float2 vbSlope = .17*slope-3.45*vbTilt*clamp(ShingleRelief,0.,2.)*(1.-.28*vbFilm);
    slope = lerp(slope,vbSlope,vbMix*vaReach);
    SurfaceAO = lerp(SurfaceAO,vbPack.r,vbMix);
}
"""

BAR_PARAMS = {"ShingleCm": 128., "PebbleMix": 1., "ShoreMix": .47, "ShingleRelief": .89}


def with_shingle(duff):
    key = "float2 printDelta=PositionCm.xy-SoilArea.xy;"
    if "VbORHMap" in duff or FLOOR not in duff:
        raise ValueError("Expected an independent F1 duff shader")
    return replace_once(duff, key, SHINGLE + key)

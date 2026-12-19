"""Optional V8 ground. Read only the two additional Terra field channels."""
if __package__:
    from . import Bedrock, Distance, Surfaces
    from .Ridge import reviewed
else:
    import Bedrock
    import Distance
    import Surfaces
    from Ridge import reviewed

BASE = "8522304d5cec09f5b5a0e174478c96f27966388e26a0c4d6dafe4c8881196924"
PARAMS = {"ValleyMix": 1., "MantleRelief": .84}

# Keep channel wetness, the beach wash and rain authoring independent of
# the long-term moisture field. A zero field or disabled control falls back
# to F4B without inventing a missing geology.
FIELDS = """
float4 veSite = saturate(float4(RockUV,SoilUV));
float veRegion = saturate(ValleyMix)*saturate(SurfaceMix)*smoothstep(0.,.88,strength)
               *step(.0001,dot(veSite,float4(1.,1.,1.,1.)));
float veLand = veRegion*vcDryLand;
float veHard = saturate(veSite.x+.026*field.x+.013*field.y);
float veSandstone = 1.-smoothstep(.36,.54,veHard);
float veQuartz = smoothstep(.63,.81,veHard);
float veSlate = 1.-veSandstone-veQuartz;
float veWetSoil = smoothstep(.18,.86,veSite.z);
float veTalus = smoothstep(.52,.86,veSite.w);
float veFines = 1.-smoothstep(.14,.48,veSite.w);
float veNear = 1.-smoothstep(.012,.066,footprint);
float veSlope = 1.-vcN.z;
float veLoose = max(veTalus,.61*veFines)*(1.-smoothstep(.27,.51,veSlope));
// Break up lobes with the same filtered fields as the soil grain. At
// either endpoint omit the hidden material's texture samples completely.
float veApron = smoothstep(.085,.82,veLoose*(1.+.61*field.x-.38*field.y+.26*field.z));
float veWeather = veSite.y+.16*field.x+.09*field.y+.04*field.z;
float veOutcrop = smoothstep(.20,.72,veWeather+.34*smoothstep(.10,.37,veSlope))
                *smoothstep(.035,.165,veSlope)*(1.-.84*veApron);
vcRock = lerp(vcRock,veOutcrop*vcDryLand,veRegion);
float3 veMineral = veSandstone*float3(1.28,1.025,.81)
                 + veSlate*float3(.70,.79,.94)
                 + veQuartz*float3(1.19,1.18,1.14);
"""

# Preserve close chips, needles and moss. At distance the warm and cool
# soil pockets still follow the dry site. Shading proxies never write water.
LOAM = """
float veHumus = saturate(.13+.71*veWetSoil+.16*veFines-.23*veTalus);
float veCover = (1.-vcMask)*(1.-veApron);
float3 veSoil = lerp(float3(1.18,.94,.72),float3(.68,.90,.74),veHumus);
veSoil *= lerp(float3(1.,1.,1.),veMineral,.26+.42*veFines);
float veEarth = veLand*veCover;
float vaAmount = saturate(SurfaceMix)*strength*lerp(saturate(turf),veCover*veNear,veLand);
"""
SOIL_TINT = """
// Retain coarse scree and finer wash colour beyond the last useful
// shingle mip. Do this before wetting so the same rain reaches both.
float3 veDust = lerp(float3(.128,.112,.091),float3(.101,.067,.042),veFines);
float3 veGravel = veMineral*veDust*clamp(1.+.48*field.x+.24*field.y,.71,1.29);
float veWash = veLand*(1.-vcMask)*veApron;
base *= lerp(float3(1.,1.,1.),veSoil,veEarth);
base = lerp(base,veGravel,veWash);
rough = lerp(rough,.79+.066*veFines-.054*veQuartz,veWash);
shade = lerp(shade,clamp(.94+.11*field.x+.18*grain,.72,1.16),veWash);
rough = lerp(rough,clamp(rough+.058*veTalus-.038*veHumus,.38,.96),veEarth);
"""


def mantle():
    # F2 already has the shared wet-film, explicit gradients and the
    # raised-chip height mask. Let the same mix serve dry talus aprons.
    swap = Surfaces.replace_once
    body = swap(Surfaces.SHINGLE, "strength*max(gravel,vbShore);",
                """strength*veRegion*veNear*max(max(gravel,vbShore),
    vcDryLand*veApron*(1.-vcMask)*(.78+.22*vbBar));""")
    body = swap(body, "base = lerp(base,vbBase,vbMix);",
                """float3 veStone = vbBase*lerp(float3(1.,1.,1.),veMineral,.66);
    float3 veSilt = lerp(float3(.063,.043,.033),float3(.185,.141,.091),vbBar);
    veStone = lerp(veStone,veSilt,.64*veFines*(1.-vbHigh));
    base = lerp(base,veStone,vbMix);""")
    body = swap(body, "ShingleRelief","MantleRelief")
    return swap(body,"vbMix*vaReach","vbMix*veNear")


def derive(source):
    swap = Surfaces.replace_once
    code = reviewed(source,BASE)
    key = "float vcMask ="
    code = swap(code,key,FIELDS+key)
    code = swap(code,"turf *= 1.-vcMask;", "turf *= (1.-vcMask)*(1.-veLand*veApron);")
    code = swap(code,"float vaAmount = saturate(SurfaceMix)*saturate(turf)*strength;",LOAM)
    key = "float reservoir = saturate(GroundWetness);"
    code = swap(code,key,SOIL_TINT+key)
    key = "vcRockColor = max(.022,vcRockColor*vdValue)"
    code = swap(code,key,"vcRockColor *= lerp(float3(1.,1.,1.),veMineral,veRegion);\n    "+key)
    key = "float vcDry = clamp(vcPack.g"
    code = swap(code,key,key+"+veRegion*(.055*veSandstone-.042*veQuartz)")
    key = "float2 printDelta=PositionCm.xy-SoilArea.xy;"
    return swap(code,key,mantle()+key)


def from_duff(duff):
    return derive(Distance.derive("Bedrock", Bedrock.bedrock(duff)))

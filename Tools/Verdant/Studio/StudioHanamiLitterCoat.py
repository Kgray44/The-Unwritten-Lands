"""Existing genuine Poly Haven broadleaf/mixed forest PBR role coat.
The 4m UV3 is authored biome litter/canopy proposal, not measured leaf cover.
No pigment multiplication, terrain height, weather, exposure, or source-map edits.
"""
import math
from StudioHanamiMeadowSurface import HLSL as BASE
from StudioHanamiHabitatMosaic import smooth

def amount(region,grass,litter,canopy,rock,patch,active):
    if any(not math.isfinite(v) or not 0<=v<=1 for v in (region,grass,litter,canopy,rock,patch,active)):raise ValueError('finite normalized authored habitat')
    return .92*active*smooth(.28,.75,region)*smooth(.30,.63,litter)*(.40+.60*smooth(.15,.55,canopy))*(1-smooth(.63,.90,grass))*(1-smooth(.30,.72,rock))*(.65+.35*smooth(.24,.58,patch))
def weights(w,region,grass,litter,canopy,rock,patch,moisture,active):
    if len(w)!=8 or any(not math.isfinite(v) or not 0<=v<=1 for v in (*w,moisture)) or abs(sum(w)-1)>1e-7:raise ValueError('normalized 8 actual PBR roles')
    a=amount(region,grass,litter,canopy,rock,patch,active);s=w[0]*a;p=w[6]*a
    out=list(w);out[0]-=s;out[6]-=p
    mix=.58+.24*smooth(.35,.75,moisture);out[1]+=(s+p)*mix;out[2]+=(s+p)*(1-mix)
    return tuple(out)
COAT="""// Authored mapped litter and canopy proposal (UV3); physical water vertices are zero.
// Preserve grass, moss, rock, needle and existing source litter. Transfer only bare soil and spring photo base.
float HCoat=.92*saturate(StudioLitterCoatActive)*smoothstep(.28,.75,saturate(StudioMappedHabitat.x))*smoothstep(.30,.63,saturate(StudioMappedLitter.x))*(.40+.60*smoothstep(.15,.55,saturate(StudioMappedLitter.y)))*(1.-smoothstep(.63,.90,saturate(StudioMappedHabitat.y)))*(1.-smoothstep(.30,.72,r))*(.65+.35*smoothstep(.24,.58,patch));
float CoatSoil=SoilW*HCoat, CoatSpring=SpringCoverW*HCoat;
SoilW-=CoatSoil; SpringCoverW-=CoatSpring;
float CoatMix=.58+.24*smoothstep(.35,.75,m);
MossLitterW+=(CoatSoil+CoatSpring)*CoatMix; LeafW+=(CoatSoil+CoatSpring)*(1.-CoatMix);
"""
assert BASE.count('float2 SpringCoverUV=')==1
HLSL=BASE.replace('float2 SpringCoverUV=',COAT+'float2 SpringCoverUV=',1)
assert HLSL.count('return saturate(base*wetDiffuse);')==1
HLSL=HLSL.replace('return saturate(base*wetDiffuse);','if(StudioWeightDebug>3.5 && StudioWeightDebug<4.5)return float3(CoatSoil+CoatSpring,MeadowW,RockW);\nreturn saturate(base*wetDiffuse);',1)

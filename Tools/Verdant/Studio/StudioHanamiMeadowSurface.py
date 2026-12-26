"""Distinct CC0 healthy grass ground surface for the opt-in Hanami meadow.
AmbientCG Grass001 (https://ambientcg.com/view?id=Grass001), CC0-1.0,
provider exact 1.4m tile; PBRProcedural method key, height-field description.
No claim this flat base is rooted grass or actual measured living cover.
"""
import math
from StudioHanamiHabitatMosaic import HLSL as BASE,smooth
SOURCE_ID="Grass001"
TILE_M=1.4
def surface_weight(region,grass,canopy,moisture,rock,patch,active):
    if any(not math.isfinite(v) or not 0<=v<=1 for v in (region,grass,canopy,moisture,rock,patch,active)):raise ValueError("finite normalized habitat")
    return .95*active*smooth(.24,.62,region)*smooth(.20,.60,grass)*(1-smooth(.40,.78,canopy))*smooth(.20,.48,moisture)*(1-smooth(.22,.57,rock))*(.70+.30*smooth(.25,.58,patch))
def weights(w,region,grass,canopy,moisture,rock,patch,active):
    if len(w)!=7 or any(not math.isfinite(v)or not 0<=v<=1 for v in w)or abs(sum(w)-1)>1e-7:raise ValueError("normalized source roles")
    a=surface_weight(region,grass,canopy,moisture,rock,patch,active)
    return tuple(v if i==4 else v*(1-a) for i,v in enumerate(w))+((1-w[4])*a,)
MEADOW="""// Source-local living grass base, not geometric or atmospheric gain.
float HMeadow=saturate(StudioMeadowSurfaceActive)*.95*smoothstep(.24,.62,saturate(StudioMappedHabitat.x))*smoothstep(.20,.60,saturate(StudioMappedHabitat.y))*(1.-smoothstep(.40,.78,c))*smoothstep(.20,.48,m)*(1.-smoothstep(.22,.57,r))*(.70+.30*smoothstep(.25,.58,patch));
float MeadowW=(1.-RockW)*HMeadow;
SoilW*=1.-HMeadow; MossLitterW*=1.-HMeadow; LeafW*=1.-HMeadow; NeedleW*=1.-HMeadow; GreenMossW*=1.-HMeadow; SpringCoverW*=1.-HMeadow;
float2 MeadowUV=UV0*1.428571429;
float3 MeadowB=MeadowBase.SampleGrad(SoilBaseSampler,MeadowUV,ddx(MeadowUV),ddy(MeadowUV)).rgb;
float3 MeadowN=UnpackNormalMap(MeadowNormal.SampleGrad(SoilNormalSampler,MeadowUV,ddx(MeadowUV),ddy(MeadowUV))).xyz;
float3 MeadowP=MeadowORH.SampleGrad(SoilORHSampler,MeadowUV,ddx(MeadowUV),ddy(MeadowUV)).rgb;
"""
assert BASE.count("float2 SpringCoverUV=")==1
HLSL=BASE.replace("float2 SpringCoverUV=",MEADOW+"float2 SpringCoverUV=",1)
# Keep all source PBR roles and exact old height/normal/roughness during the new comparison.
for prefix,suffix in (("float3 base=","B"),("float3 normal=","N"),("float rough=","P.g"),("float ao=","P.r")):
    lines=HLSL.splitlines()
    i=next(i for i,line in enumerate(lines)if line.startswith(prefix))
    lines[i]=lines[i].rstrip(";")+f"+Meadow{suffix}*MeadowW;"
    HLSL="\n".join(lines)+"\n"

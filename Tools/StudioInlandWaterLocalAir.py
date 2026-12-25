"""Future optical derivative consuming the shared near-water airflow grid.
No material author, texture upload, runtime binding or transport is implied.
"""
import math
from hashlib import sha256
from StudioInlandWaterV3 import patch as patch_v3, BLOCK, WAVELENGTHS, SLOPES, ANGLES
from StudioInlandWaterV2 import once
DERIVATIVE_PACKAGE='/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterLocalAir'
V3_SHA='e8c8a344a2d9c8d62f2b578daf9eb86871e5e08cd58532cd0322c79980f63cdd'
# New graph inputs require real texture-object parameter, vector parameter and
# scalar validity control. Two coherent frame textures are sampled only when
# all contributing nodes are valid; signed XY is world m/s, Z gust diagnostic,
# W valid. No local gust multiplier or fictitious current.
REQUIRED_CUSTOM_INPUTS=('StudioLocalAirBefore','StudioLocalAirAfter','StudioLocalAirGrid','StudioLocalAirBlend','StudioLocalAirValid')
LOCAL_FIELD=r"""
float2 studioOpticalWind=wind;
bool studioLocalValid=false;
if(StudioLocalAirValid>.5 && StudioLocalAirGrid.z>0. && StudioLocalAirGrid.w==9.)
{
    float2 studioGridXY=(p-StudioLocalAirGrid.xy)/StudioLocalAirGrid.z;
    if(all(studioGridXY>=0.)&&all(studioGridXY<=8.))
    {
        int2 studioCell=min(int2(floor(studioGridXY)),int2(7,7));
        float2 studioFrac=studioGridXY-float2(studioCell);
        float4 studioBlend=float4((1.-studioFrac.x)*(1.-studioFrac.y),studioFrac.x*(1.-studioFrac.y),(1.-studioFrac.x)*studioFrac.y,studioFrac.x*studioFrac.y);
        int2 studioOffsets[4]={int2(0,0),int2(1,0),int2(0,1),int2(1,1)};
        float2 studioValue=0.;
        studioLocalValid=true;
        [unroll] for(int studioNode=0;studioNode<4;++studioNode)
        {
            if(studioBlend[studioNode]<=.0000001)continue;
            int3 studioAddress=int3(studioCell+studioOffsets[studioNode],0);
            float4 studioA=StudioLocalAirBefore.Load(studioAddress);
            float4 studioB=StudioLocalAirAfter.Load(studioAddress);
            if(studioA.a<.999||studioB.a<.999){studioLocalValid=false;continue;}
            studioValue+=studioBlend[studioNode]*lerp(studioA.rg,studioB.rg,saturate(StudioLocalAirBlend));
        }
        if(studioLocalValid)studioOpticalWind=studioValue;
    }
}
float studioU=length(studioOpticalWind);
float studioResponse=smoothstep(.25,4.5,studioU);
// Carrier coordinates/bearing remain anchored to the owner's regional axis;
// local direction affects normalized spectrum energy, not every phase origin.
float studioReferenceU=length(wind);
float2 studioAxis=wind/max(studioReferenceU,.001);
float2 studioCross=float2(-studioAxis.y,studioAxis.x);
float2 studioLocalAxis=studioOpticalWind/max(studioU,.001);
"""
DIRECTIONAL_ENERGY=r"""
float studioDirectionalWeight[12];
float studioWeightedEnergy=0.,studioBaseEnergy=0.;
[unroll] for(int studioBand=0;studioBand<12;++studioBand)
{
    float2 studioBandDir=studioAxis*cos(studioAngles[studioBand])+studioCross*sin(studioAngles[studioBand]);
    float studioBias=dot(studioBandDir,studioLocalAxis)-dot(studioBandDir,studioAxis);
    studioDirectionalWeight[studioBand]=studioLocalValid?exp(studioBias):1.;
    float studioE=studioSlopes[studioBand]*studioSlopes[studioBand];
    studioWeightedEnergy+=studioE*studioDirectionalWeight[studioBand]*studioDirectionalWeight[studioBand];
    studioBaseEnergy+=studioE;
}
float studioEnergyNorm=sqrt(studioBaseEnergy/max(.0000001,studioWeightedEnergy));
"""
def patch(code):
    prior=patch_v3(code)
    if sha256(prior.encode()).hexdigest()!=V3_SHA:raise ValueError('Exact verified V3 optical source differs')
    result=once(prior,'float studioU=length(wind);\nfloat studioResponse=smoothstep(.25,4.5,studioU);\nfloat2 studioAxis=wind/max(studioU,.001);\nfloat2 studioCross=float2(-studioAxis.y,studioAxis.x);',LOCAL_FIELD)
    result=once(result,'[unroll] for(int studioWave=0;studioWave<12;++studioWave)',DIRECTIONAL_ENERGY+'\n[unroll] for(int studioWave=0;studioWave<12;++studioWave)')
    return once(result,'float studioSlope=studioResponse*studioSlopes[studioWave];','float studioSlope=studioResponse*studioSlopes[studioWave]*studioDirectionalWeight[studioWave]*studioEnergyNorm;')
def energy_weights(reference,local,valid=True):
    r=math.hypot(*reference);u=math.hypot(*local)
    if not valid:local=reference;u=r
    aa=(reference[0]/max(r,.001),reference[1]/max(r,.001))
    cr=(-aa[1],aa[0]);ll=(local[0]/max(u,.001),local[1]/max(u,.001))
    ds=[tuple(aa[j]*math.cos(a)+cr[j]*math.sin(a) for j in range(2)) for a in ANGLES]
    ww=[math.exp(sum(d[j]*(ll[j]-aa[j]) for j in range(2))) if valid else 1. for d in ds]
    b=sum(v*v for v in SLOPES);n=math.sqrt(b/sum((v*w)**2 for v,w in zip(SLOPES,ww)))
    f=max(0.,min(1.,(u-.25)/(4.5-.25)));response=f*f*(3-2*f)
    return ds,[response*v*w*n for v,w in zip(SLOPES,ww)]

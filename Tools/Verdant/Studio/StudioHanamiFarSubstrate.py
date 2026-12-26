"""Connected terrain PBR substrate across the entire named Hanami world, not geometry.
Existing source Grass001 (CC0, tile 1.4m), photographed leaf/duff/moss PBR.
No view distance, light gain, source recolor, new physical coverage or global settings.
"""
from StudioHanamiMeadowSurface import HLSL as BASE
import math
def smooth(a,b,x):
 t=max(0.,min(1.,(x-a)/(b-a)));return t*t*(3.-2.*t)
def habitat(g,c,m,r,l,n,q,d=20.,wet=False):
 if any(not math.isfinite(x) or not 0<=x<=1 for x in (g,c,m,r,l,n)) or not math.isfinite(q) or q<0 or not math.isfinite(d) or d<0:raise ValueError('finite habitat')
 if wet:return 0.,0.
 k=smooth(1.9,6.4,d)*(1-smooth(.28,.52,q))*smooth(.85,.97,n)*(1-smooth(.28,.66,r))
 return k*smooth(.20,.64,g)*(1-smooth(.28,.68,c))*smooth(.16,.46,m), k*smooth(.22,.65,l)*smooth(.22,.62,c)*(1-smooth(.48,.86,g))*(.55+.45*smooth(.18,.60,m))
def weights(w,meadow,forest,moisture,patch,active):
 if len(w)!=8 or abs(sum(w)-1)>1e-7 or any(not math.isfinite(v) or not 0<=v<=1 for v in (*w,meadow,forest,moisture,patch,active)):raise ValueError('normalized roles')
 a=.94*active*meadow*(.82+.18*smooth(.25,.60,patch)); b=.91*active*forest*(1-a)
 q=list(w);rock=q[4]
 for i in (0,1,2,3,5,6,7):q[i]*=1-a-b
 q[7]+=(1-rock)*a
 moss=.32*smooth(.48,.80,moisture);mix=.62+.16*smooth(.30,.75,moisture)
 q[5]+=(1-rock)*b*moss;q[1]+=(1-rock)*b*(1-moss)*mix;q[2]+=(1-rock)*b*(1-moss)*(1-mix)
 return tuple(q)
BLOCK="""// Mapped habitat continuity, including terrain outside registered rooted plant radius.
// Actual PBR role transfers conserve weights and retain complete RockW.
float FarMeadow=.94*saturate(StudioFarSubstrateActive)*saturate(StudioMappedFarSubstrate.x)*(.82+.18*smoothstep(.25,.60,patch));
float FarForest=.91*saturate(StudioFarSubstrateActive)*saturate(StudioMappedFarSubstrate.y)*(1.-FarMeadow);
float FarRemain=1.-FarMeadow-FarForest;
SoilW*=FarRemain; MossLitterW*=FarRemain; LeafW*=FarRemain; NeedleW*=FarRemain; GreenMossW*=FarRemain; SpringCoverW*=FarRemain; MeadowW*=FarRemain;
MeadowW+=(1.-RockW)*FarMeadow;
float FarMoss=.32*smoothstep(.48,.80,m),FarMix=.62+.16*smoothstep(.30,.75,m);
GreenMossW+=(1.-RockW)*FarForest*FarMoss;
MossLitterW+=(1.-RockW)*FarForest*(1.-FarMoss)*FarMix;
LeafW+=(1.-RockW)*FarForest*(1.-FarMoss)*(1.-FarMix);
"""
assert BASE.count("float2 SpringCoverUV=")==1
HLSL=BASE.replace("float2 SpringCoverUV=",BLOCK+"float2 SpringCoverUV=",1)
# Explicit diagnostic role RGB (only on requested weight mode, ordinary default zero).
assert HLSL.count("if(StudioWeightDebug>1.5)")==1
HLSL=HLSL.replace("if(StudioWeightDebug>1.5)","if(StudioWeightDebug>3.5 && StudioWeightDebug<4.5)return float3(MeadowW,LeafW+MossLitterW+GreenMossW,RockW);if(StudioWeightDebug>1.5)",1)

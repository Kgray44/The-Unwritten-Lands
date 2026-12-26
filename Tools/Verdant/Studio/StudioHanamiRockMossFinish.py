"""Surface-only moss colony finish on authentic rocky substrate.
Poly Haven mossy_rock 3m CC0 and ambientCG Moss001 .45m CC0 surface photogrammetry.
No new texture, inferred lichen, root/terrain/actual water-film change or color multiplier.
The existing dry mapped woodland role already enforces physical slope eligibility.
Patch prevalence is an authored habitat trial; never claim measured species/coverage.
"""
from StudioHanamiGroundAntiRepeat3m import HLSL as BASE
import math

def smooth(a,b,x):
 v=max(0.,min(1.,(x-a)/(b-a)));return v*v*(3.-2.*v)
def finish(m,c,e,wood,noise,active):
 if any(not math.isfinite(x)or not 0<=x<=1 for x in (m,c,e,wood,noise,active)):raise ValueError('normalized actual owner habitat')
 habitat=smooth(.48,.78,m)*smooth(.24,.64,c)*(1.-smooth(.45,.85,e))*smooth(.02,.20,wood)
 if habitat<=0:return 0.
 th=1.-.42*habitat
 return active*smooth(th-.025,th+.025,noise)*smooth(.04,.20,habitat)
BLOCK="""// Existing real moss scan, not lichen claims. Surface finish only on actual
// mapped dry/soil-retaining woodland, humid and sheltered rock. Physical wet
// vertices already carry zero Woodland UV. No wet-film response authored here.
float RockMossHab=smoothstep(.48,.78,m)*smoothstep(.24,.64,c)*(1.-smoothstep(.45,.85,e))*smoothstep(.02,.20,saturate(StudioMappedFarSubstrate.y));
float RockMossNoise=.76*field.noiseCell(metres+float2(31.4,-17.2),1.65)+.24*field.noiseCell(metres+float2(-12.3,8.9),.42);
float RockMossTh=1.-.42*RockMossHab;
float RockMossAmount=saturate(StudioRockMossFinishActive)*smoothstep(RockMossTh-.025,RockMossTh+.025,RockMossNoise)*smoothstep(.04,.20,RockMossHab);
// Blend only the existing Rock role optics after all height/role weight decisions.
// Actual .45m Moss001 PBR replaces local cover, never re-tints the source rock.
if(RockMossAmount>0.){RockB=lerp(RockB,GreenMossB,RockMossAmount);
RockN=normalize(lerp(RockN,GreenMossN,RockMossAmount));
RockP.rg=lerp(RockP.rg,GreenMossP.rg,RockMossAmount);}
"""
assert BASE.count('float3 base=')==1
HLSL=BASE.replace('float3 base=',BLOCK+'float3 base=',1)
needle='if(StudioWeightDebug>4.5 && StudioWeightDebug<5.5)';assert HLSL.count(needle)==1
HLSL=HLSL.replace(needle,'if(StudioWeightDebug>5.5 && StudioWeightDebug<6.5)return float3(RockW,RockW*RockMossAmount,RockMossAmount);\n'+needle,1)

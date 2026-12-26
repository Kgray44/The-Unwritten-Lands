"""Independent extension: only actual 3.001m MossLitter and 3m Rock.
Prior Meadow/SpringCover controls unchanged. Same source PBR/scale, no pigment gain.
"""
from StudioHanamiGroundAntiRepeat import HLSL as BASE
# The common helper must precede original MossLitter/Rock height/normal samples.
start=BASE.index('// Exact fixed 6m world-local triangle partition;');end=BASE.index('float2 MeadowUV=',start)
helper=BASE[start:end].replace('repeatField.tri(metres,','repeatField.tri(UV0*2.,')
HLSL=BASE[:start]+BASE[end:];HLSL=HLSL.replace('float2 SoilUV=',helper+'float repeat3mEnable=saturate(StudioAntiRepeat3mActive)*saturate(StudioFarSubstrateActive);\nfloat2 SoilUV=',1)
for role,seed in [('MossLitter','0xd70af9c3u'),('Rock','0x3f916ce5u')]:
 uv=role+'UV';parts=HLSL.splitlines();i=next(i for i,v in enumerate(parts)if v.startswith('float2 '+uv+'='));parts.insert(i+1,f'float2 {role}DX=ddx({uv}), {role}DY=ddy({uv}); float {role}Repeat=repeat3mEnable*smoothstep(.035,.12,max(length({role}DX),length({role}DY)));');HLSL='\n'.join(parts)+'\n'
 for tex,sampler in [('Base','SoilBaseSampler'),('Normal','SoilNormalSampler'),('ORH','SoilORHSampler')]:
  original=f'{role}{tex}.SampleGrad({sampler},{uv},ddx({uv}),ddy({uv}))';assert HLSL.count(original)==1
  HLSL=HLSL.replace(original,f'repeatField.sample3({role}{tex},{sampler},{uv},{role}DX,{role}DY,repeatA,repeatB,repeatC,repeatW,{seed},{role}Repeat)')
# Debug mode 5 only: exact normalized effective sampled role weights, not surface color or plant coverage.
needle='if(StudioWeightDebug>.5 && StudioWeightDebug<1.5)';assert HLSL.count(needle)==1
HLSL=HLSL.replace(needle,'if(StudioWeightDebug>4.5 && StudioWeightDebug<5.5)return float3(MossLitterW,RockW,saturate(1.-MossLitterW-RockW));\n'+needle,1)

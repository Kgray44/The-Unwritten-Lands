"""Exact source-role tiling mitigation; same source textures and metre periods.
Independent far-only material derivative; no pigment gain or displacement.
World-anchored triangular partition; identical translation/weights for each PBR map.
"""
from StudioHanamiGroundContinuity import HLSL as BASE
import math

def triangle(p):
 x,y=(v/6. for v in p);i,j=math.floor(x),math.floor(y);a,b=x-i,y-j
 if a+b<=1:return ((i,j),(i+1,j),(i,j+1)),(1-a-b,a,b)
 return ((i+1,j+1),(i,j+1),(i+1,j)),(a+b-1,1-a,1-b)

def patch_weights(p):
 nodes,w=triangle(p);w=tuple(v*v for v in w);return nodes,tuple(v/sum(w) for v in w)

BLOCK="""// Exact fixed 6m world-local triangle partition; offsets in source-tile UV units.
struct HanamiRepeat {
 uint hash2(int2 ij,uint seed){uint h=uint(ij.x)*0x9e3779b9u+uint(ij.y)*0x85ebca6bu+seed;h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;return h^(h>>16);}
 float2 phase(int2 ij,uint seed){uint h=hash2(ij,seed);return float2(h&65535u,h>>16)/65535.;}
 void tri(float2 p,out int2 A,out int2 B,out int2 C,out float3 w){float2 q=p/6.;int2 i=int2(floor(q));float2 f=frac(q);if(f.x+f.y<=1.){A=i;B=i+int2(1,0);C=i+int2(0,1);w=float3(1.-f.x-f.y,f.x,f.y);}else{A=i+1;B=i+int2(0,1);C=i+int2(1,0);w=float3(f.x+f.y-1.,1.-f.x,1.-f.y);}w*=w;w/=dot(w,float3(1,1,1));}
 float3 sample3(Texture2D Tex,SamplerState Samp,float2 uv,float2 dx,float2 dy,int2 A,int2 B,int2 C,float3 w,uint seed,float amount){
  if(amount<=0.)return Tex.SampleGrad(Samp,uv,dx,dy).rgb;
  float3 p=Tex.SampleGrad(Samp,uv+phase(A,seed),dx,dy).rgb*w.x+Tex.SampleGrad(Samp,uv+phase(B,seed),dx,dy).rgb*w.y+Tex.SampleGrad(Samp,uv+phase(C,seed),dx,dy).rgb*w.z;
  if(amount>=1.)return p;return lerp(Tex.SampleGrad(Samp,uv,dx,dy).rgb,p,amount);}
}; HanamiRepeat repeatField;
int2 repeatA,repeatB,repeatC;float3 repeatW;repeatField.tri(metres,repeatA,repeatB,repeatC,repeatW);
// Gate only distant texel footprints, never camera distance or a false vegetation mask.
float repeatEnable=saturate(StudioAntiRepeatActive)*saturate(StudioFarSubstrateActive);
"""
assert BASE.count('float2 MeadowUV=')==1
HLSL=BASE.replace('float2 MeadowUV=',BLOCK+'float2 MeadowUV=',1)
for role,seed in [('Meadow','0x6f4a7c15u'),('SpringCover','0x8523a91du')]:
 uv=role+'UV';needle=f'float2 {uv}='
 # Derivatives captured before dynamic per-footprint selection, unchanged source scale.
 parts=HLSL.splitlines();i=next(i for i,v in enumerate(parts)if v.startswith(needle))
 parts.insert(i+1,f'float2 {role}DX=ddx({uv}), {role}DY=ddy({uv}); float {role}Repeat=repeatEnable*smoothstep(.035,.12,max(length({role}DX),length({role}DY)));')
 HLSL='\n'.join(parts)+'\n'
 for tex,sampler in [('Base','SoilBaseSampler'),('Normal','SoilNormalSampler'),('ORH','SoilORHSampler')]:
  original=f'{role}{tex}.SampleGrad({sampler},{uv},ddx({uv}),ddy({uv}))'
  assert HLSL.count(original)==1
  HLSL=HLSL.replace(original,f'repeatField.sample3({role}{tex},{sampler},{uv},{role}DX,{role}DY,repeatA,repeatB,repeatC,repeatW,{seed},{role}Repeat)')
# Normal unpacking requires float4, not a RGB-only sample type: preserve original alpha.
HLSL=HLSL.replace('float3 sample3(', 'float4 sample3(').replace('float3 p=Tex.SampleGrad','float4 p=Tex.SampleGrad')
# All helper return/sample values are true RGBA before source unpack and output .rgb.
start=HLSL.index(' float4 sample3(');end=HLSL.index('}; HanamiRepeat',start)
HLSL=HLSL[:start]+HLSL[start:end].replace(').rgb',')')+HLSL[end:]

"""Actual Ground037 height-field parallax candidate. Shading only, no collision or depth displacement.
Provider gives 2.1m X/Y but dimensionZ=0: 12mm is a bounded visual trial,
not a measured physical vertical calibration. Original PBR and role blend stay exact.
"""
from StudioHanamiSpringFloorMaterial import HLSL as BASE
import math
SOURCE_METRES=2.10
MAX_DEPTH_M=.012
STEPS=12
# Exact existing linear packed source ORH blue, raw Ground037 1st/99th
# percentiles 102/255 and 164/255. No synthetic height or pigment.
HEIGHT_LO=102./255.;HEIGHT_HI=164./255.
def unit(x):return max(0.,min(1.,x))
def smooth(a,b,x):
 t=unit((x-a)/(b-a));return t*t*(3.-2.*t)
def depth(h):return 1.-unit((h-HEIGHT_LO)/(HEIGHT_HI-HEIGHT_LO))
def offset(uv,view,depth_m,role,footprint,sample):
 if not all(math.isfinite(v) for v in (*uv,*view,depth_m,role,footprint)):raise ValueError('finite material query')
 x,y,z=view;d=max(0.,min(MAX_DEPTH_M,depth_m))*smooth(.08,.30,z)*smooth(.20,.65,role)*(1.-smooth(.003,.008,footprint))
 if d<=0. or z<=.08 or math.hypot(x,y)<1.e-7:return uv
 sx,sy=x/max(.30,z)*d/SOURCE_METRES,y/max(.30,z)*d/SOURCE_METRES
 def query(t):return depth(sample((uv[0]-sx*t)%1.,(uv[1]-sy*t)%1.))
 old_t=0.;old_gap=query(0.)
 if old_gap<=0.:return uv
 for k in range(1,STEPS+1):
  t=k/STEPS;gap=query(t)-t
  if gap<=0.:
   blend=old_gap/max(1.e-6,old_gap-gap);hit=old_t+(t-old_t)*unit(blend)
   return uv[0]-sx*hit,uv[1]-sy*hit
  old_t,old_gap=t,gap
 return uv[0]-sx,uv[1]-sy
# MaterialTemplate.ush's FMaterialPixelParameters.CameraVector is explicitly
# normalized surface->camera; TangentToWorld rows are tangent axes and normal.
# Use existing native tangent frame, not a screen-space camera projection.
RELIEF_BLOCK='''float3 SpringViewTS = mul((float3x3)Parameters.TangentToWorld,(float3)Parameters.CameraVector);
float2 SpringDx=ddx(SpringCoverUV), SpringDy=ddy(SpringCoverUV);
float SpringFootprint=max(length(SpringDx),length(SpringDy));
float SpringDepthM=clamp(StudioSpringReliefM,0.,.012)*smoothstep(.08,.30,SpringViewTS.z)*smoothstep(.20,.65,SpringCoverW)*(1.-smoothstep(.003,.008,SpringFootprint));
if(SpringDepthM>0. && SpringViewTS.z>.08 && length(SpringViewTS.xy)>1e-7){
    float2 SpringRay=SpringViewTS.xy/max(.30,SpringViewTS.z)*(SpringDepthM/2.1);
    float OldT=0.;
    float OldGap=1.-saturate((SpringCoverORH.SampleGrad(SoilORHSampler,SpringCoverUV,SpringDx,SpringDy).b-(102./255.))/((164.-102.)/255.));
    float SpringHit=0.;
    if(OldGap>0.){
        SpringHit=1.;
        [loop] for(int SpringStep=1;SpringStep<=12;++SpringStep){
            float T=float(SpringStep)/12.;
            float H=SpringCoverORH.SampleGrad(SoilORHSampler,SpringCoverUV-SpringRay*T,SpringDx,SpringDy).b;
            float Gap=1.-saturate((H-(102./255.))/((164.-102.)/255.))-T;
            if(Gap<=0.){SpringHit=lerp(OldT,T,saturate(OldGap/max(1e-6,OldGap-Gap)));break;}
            OldT=T;OldGap=Gap;
        }
    }
    SpringCoverUV-=SpringRay*SpringHit;
}
'''
# Existing role weights, all other surfaces, all source texture sampling and
# authored normal/AO/roughness unchanged. The Spring role's maps share one ray.
needle='float3 SpringCoverB='
assert BASE.count(needle)==1
HLSL=BASE.replace(needle,RELIEF_BLOCK+needle)
# Use pre-ray gradients for all three maps; avoid discontinuous ray-hit mip selection.
HLSL=HLSL.replace("ddx(SpringCoverUV),ddy(SpringCoverUV)","SpringDx,SpringDy")

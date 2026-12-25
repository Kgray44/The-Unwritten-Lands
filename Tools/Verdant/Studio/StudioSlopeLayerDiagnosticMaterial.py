"""Actual GPU diagnosis of baseline scan projection; no release shader."""
from StudioGroundMaterial import HLSL as BASELINE,PARAMS as BASE_PARAMS,LAYERS,TILE_METRES
PARAMS={**BASE_PARAMS,"StudioSlopeDiagnosticMode":0.}
STEEP_TILE_METRES=TILE_METRES
MODES={0:"baseline_pbr",1:"final_rock_moss_soil_weights",2:"final_leaf_needle_weight_sum",3:"uv0_world_error_cm",4:"uv0_jacobian_footprint",5:"raw_rock_uv0",6:"raw_rock_world_xy",7:"raw_rock_world_triplanar_same_scale",8:"smooth_geometry_normal",9:"raw_soil_uv0",10:"raw_leaf_uv0",11:"raw_needle_uv0",12:"raw_moss_uv0"}
needle="return saturate(base*wetDiffuse);"
assert BASELINE.count(needle)==1
DEBUG=r"""
// Diagnostic BaseColor only; normal/rough/AO retain exact V1 PBR outputs.
// All baseline texture samples and original terrain geometry are unchanged.
int mode=int(StudioSlopeDiagnosticMode+.5);
float2 worldUV=WorldCm.xy*.005;
if(mode==1)return float3(RockW,MossW,SoilW);
if(mode==2)return float3(LeafW,NeedleW,SoilW+MossW+LeafW+NeedleW+RockW);
if(mode==3){
    float2 errorM=2.*(UV0-worldUV);
    return saturate(float3(abs(errorM)*100.,length(errorM)*100.));
}
if(mode==4){
    // Singular values of pixel-to-world XY Jacobian, metres/pixel.
    float2 X=ddx(UV0)*2.,Y=ddy(UV0)*2.;
    float A=dot(X,X),B=dot(X,Y),C=dot(Y,Y);
    float d=sqrt(max(0.,(A-C)*(A-C)+4.*B*B));
    float major=sqrt(max(0.,.5*(A+C+d))),minor=sqrt(max(1.e-12,.5*(A+C-d)));
    return saturate(float3(log2(max(1.,major/minor))/6.,log2(1.+major*100.)/10.,log2(1.+minor*100.)/10.));
}
if(mode==5)return RockB;
float2 rockWorld=worldUV*(2./5.5);
if(mode==6)return RockBase.SampleGrad(SoilBaseSampler,rockWorld,ddx(rockWorld),ddy(rockWorld)).rgb;
float3 gn=normalize(GeometryNormal);
if(mode==7){
    float3 p=WorldCm/550.,px=ddx(p),py=ddy(p),a=abs(gn);
    a/=max(.00001,a.x+a.y+a.z);
    return RockBase.SampleGrad(SoilBaseSampler,p.yz,px.yz,py.yz).rgb*a.x+
           RockBase.SampleGrad(SoilBaseSampler,p.xz,px.xz,py.xz).rgb*a.y+
           RockBase.SampleGrad(SoilBaseSampler,p.xy,px.xy,py.xy).rgb*a.z;
}
if(mode==8)return .5+.5*gn;
if(mode==9)return SoilB;
if(mode==10)return LeafB;
if(mode==11)return NeedleB;
if(mode==12)return MossB;
return saturate(base*wetDiffuse);
"""
HLSL=BASELINE.replace(needle,DEBUG,1)

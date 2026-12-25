"""Opt-in V1 steep ground projection, authentic existing scans only."""
from StudioGroundMaterial import HLSL as V1, TILE_METRES, PARAMS, LAYERS
import math
PROJECTED=("Moss","Rock")
DETAIL_METRES={"Moss":1.001,"Rock":1.1}

def projection_weights(nx,ny,nz):
    mag=math.sqrt(nx*nx+ny*ny+nz*nz); nx,ny,nz=[v/mag for v in (nx,ny,nz)]
    g=math.hypot(nx,ny)/max(.00001,nz)
    q=max(0.,min(1.,(g-.25)/(.90-.25))); q=q*q*(3-2*q)
    # Squared normal component weights; exact flat path.
    return q*nx*nx,q*ny*ny,1-q*(nx*nx+ny*ny)

def build_hlsl():
    code=V1
    prefix="""// Studio slope derivative: original local XY, true world height; no WPO/PDO.
float3 gn=normalize(GeometryNormal);
float grade=length(gn.xy)/max(.00001,gn.z);
float slopeMix=smoothstep(.25,.90,grade);
float3 axisW=float3(slopeMix*gn.x*gn.x,slopeMix*gn.y*gn.y,1.-slopeMix*dot(gn.xy,gn.xy));
float sx=gn.x<0?-1.:1., sy=gn.y<0?-1.:1.;
float3 tx=normalize(float3(1.,0.,-gn.x/max(.00001,gn.z)));
float3 ty=normalize(cross(gn,tx));
float3 Pm=float3(UV0*2.,WorldCm.z*.01);
"""
    code=code.replace("float m=saturate",prefix+"float m=saturate",1)
    for name in PROJECTED:
        scale=1./TILE_METRES[name]
        line=f"float3 {name}P={name}ORH.SampleGrad(SoilORHSampler,{name}UV,ddx({name}UV),ddy({name}UV)).rgb;"
        assert code.count(line)==1
        extra=[f"float2 {name}X=Pm.yz*float2(sx,1.)*{scale:.9f};",f"float2 {name}Y=Pm.xz*float2(-sy,1.)*{scale:.9f};"]
        for axis in ('X','Y'):
            u=f"{name}{axis}"
            extra += [f"float3 {u}B={name}Base.SampleGrad(SoilBaseSampler,{u},ddx({u}),ddy({u})).rgb;",
                      f"float3 {u}P={name}ORH.SampleGrad(SoilORHSampler,{u},ddx({u}),ddy({u})).rgb;",
                      f"float3 {u}N=UnpackNormalMap({name}Normal.SampleGrad(SoilNormalSampler,{u},ddx({u}),ddy({u}))).xyz;"]
        # Surface-gradient normal reorientation: projected planar map tangent
        # slopes in common physical tangent frame; flat maps return unchanged gn.
        extra += [f"{name}B={name}B*axisW.z+{name}XB*axisW.x+{name}YB*axisW.y;",
                  f"{name}P={name}P*axisW.z+{name}XP*axisW.x+{name}YP*axisW.y;",
                  f"float3 {name}GX=float3(0.,sx*{name}XN.x,{name}XN.y)/max(.18,{name}XN.z);",
                  f"float3 {name}GY=float3(-sy*{name}YN.x,0.,{name}YN.y)/max(.18,{name}YN.z);",
                  f"float2 {name}G={name}N.xy/max(.18,{name}N.z)*axisW.z+float2(dot({name}GX,tx),dot({name}GX,ty))*axisW.x+float2(dot({name}GY,tx),dot({name}GY,ty))*axisW.y;"]
        # Fine relief only normal, same source and scale. Do not amplify base color
        # repeats; derivative-filtered texture sampling and low bounded strength.
        fine=1./DETAIL_METRES[name]
        extra += [f"float2 {name}DX=Pm.yz*float2(sx,1.)*{fine:.9f};",
                  f"float2 {name}DY=Pm.xz*float2(-sy,1.)*{fine:.9f};",
                  f"float2 {name}DZ=Pm.xy*{fine:.9f};"]
        for axis in ('X','Y','Z'):
            u=f"{name}D{axis}"
            extra += [f"float3 {u}N=UnpackNormalMap({name}Normal.SampleGrad(SoilNormalSampler,{u},ddx({u}),ddy({u}))).xyz;"]
        extra += [f"float3 {name}DGX=float3(0.,sx*{name}DXN.x,{name}DXN.y)/max(.3,{name}DXN.z);",
                  f"float3 {name}DGY=float3(-sy*{name}DYN.x,0.,{name}DYN.y)/max(.3,{name}DYN.z);",
                  f"float2 {name}DG={name}DZN.xy/max(.3,{name}DZN.z)*axisW.z+float2(dot({name}DGX,tx),dot({name}DGX,ty))*axisW.x+float2(dot({name}DGY,tx),dot({name}DGY,ty))*axisW.y;",
                  f"{name}N=lerp({name}N,normalize(float3({name}G+clamp({name}DG,-1.,1.)*.24,1.)),slopeMix);"]
        code=code.replace(line,line+"\n"+"\n".join(extra),1)
    return code

HLSL=build_hlsl()

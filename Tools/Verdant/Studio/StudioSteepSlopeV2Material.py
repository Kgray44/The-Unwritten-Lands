"""V2 ground optics: world-coordinate, true projected-area weights, authentic scans."""
from StudioGroundMaterial import HLSL as V1, TILE_METRES as SOURCE_TILE_METRES, PARAMS, LAYERS
import math
PROJECTED=("Moss","Rock")
ROCK_METRES=3.25 # test scale, NOT a measured actual relief or calibrated scan size
TILE_METRES={**SOURCE_TILE_METRES,"Rock":ROCK_METRES}
def projection_weights(nx,ny,nz):
    # Normalized orthogonal projected surface areas, not arbitrary slope attenuation.
    a=tuple(abs(v) for v in (nx,ny,nz)); return tuple(v/sum(a) for v in a)
def build_hlsl():
    code=V1
    prefix="""// World-space projection with actual triangle derivative normal, no UV interpolation dependence.
float3 gn=normalize(GeometryNormal);
float3 Pm=WorldCm*.01;
float3 rawFace=cross(ddx(Pm),ddy(Pm));
float3 fn=dot(rawFace,rawFace)>1e-14?normalize(rawFace):gn;
fn=dot(fn,gn)<0?-fn:fn;
float3 axisA=abs(fn);
float3 axisW=axisA/max(1e-5,axisA.x+axisA.y+axisA.z);
float sx=fn.x<0?-1.:1., sy=fn.y<0?-1.:1.;
float3 tx=normalize(float3(1.,0.,-gn.x/max(.00001,gn.z)));
float3 ty=normalize(cross(gn,tx));
"""
    code=code.replace("float m=saturate",prefix+"float m=saturate",1)
    for name in LAYERS:
        old_scale=2./SOURCE_TILE_METRES[name]
        scale=1./(ROCK_METRES if name=="Rock" else TILE_METRES[name])
        old_uv=f"float2 {name}UV=UV0*{old_scale:.9f};"
        # On ordinary ground keep original UV and exact scan size. Only the two
        # selected rock/moss layers get world projections, with fixed scales.
        if name not in PROJECTED:continue
        new_uv=f"float2 {name}UV=Pm.xy*{scale:.9f};"
        assert code.count(old_uv)==1;code=code.replace(old_uv,new_uv,1)
        old_p=f"float3 {name}P={name}ORH.SampleGrad(SoilORHSampler,{name}UV,ddx({name}UV),ddy({name}UV)).rgb;"
        extra=[f"float2 {name}X=Pm.yz*float2(sx,1.)*{scale:.9f};",f"float2 {name}Y=Pm.xz*float2(-sy,1.)*{scale:.9f};"]
        # Analytic undifferentiated signs: never take ddx of a sign-flipped
        # coordinate across a face boundary or place implicit sample derivatives
        # in dynamically divergent branches.
        for axis,coord,sign in [('X','yz','float2(sx,1.)'),('Y','xz','float2(-sy,1.)')]:
            u=f"{name}{axis}";dx=f"ddx(Pm.{coord})*{sign}*{scale:.9f}";dy=f"ddy(Pm.{coord})*{sign}*{scale:.9f}"
            extra += [f"float3 {u}B={name}Base.SampleGrad(SoilBaseSampler,{u},{dx},{dy}).rgb;",
                      f"float3 {u}P={name}ORH.SampleGrad(SoilORHSampler,{u},{dx},{dy}).rgb;",
                      f"float3 {u}N=UnpackNormalMap({name}Normal.SampleGrad(SoilNormalSampler,{u},{dx},{dy})).xyz;"]
        # True surface gradient projected into common smoothed native tangent frame.
        # Unlike the held V1 slope derivative there is no extra slopeMix multiplier
        # or arbitrary secondary normal octave; surface color, normal, height and ORH
        # use the same physical coordinate basis and same projection weights.
        extra += [f"{name}B={name}B*axisW.z+{name}XB*axisW.x+{name}YB*axisW.y;",
                  f"{name}P={name}P*axisW.z+{name}XP*axisW.x+{name}YP*axisW.y;",
                  f"float3 {name}GZ=float3({name}N.xy,0.)/max(.18,{name}N.z);",
                  f"float3 {name}GX=float3(0.,sx*{name}XN.x,{name}XN.y)/max(.18,{name}XN.z);",
                  f"float3 {name}GY=float3(-sy*{name}YN.x,0.,{name}YN.y)/max(.18,{name}YN.z);",
                  f"float3 {name}G={name}GZ*axisW.z+{name}GX*axisW.x+{name}GY*axisW.y;",
                  f"{name}N=normalize(float3(dot({name}G,tx),dot({name}G,ty),1.));"]
        code=code.replace(old_p,old_p+"\n"+"\n".join(extra),1)
    return code
HLSL=build_hlsl()

"""Continuous source scan triplanar projection; no displacement or terrain edits."""
from StudioGroundMaterial import HLSL as BASELINE,TILE_METRES,PARAMS,LAYERS
import math
PROJECTED=("Moss","Rock")
STEEP_TILE_METRES={**TILE_METRES,"Rock":3.25}
EPSILON=.015
def smooth(a,b,x):
    q=max(0.,min(1.,(x-a)/(b-a)));return q*q*(3.-2.*q)
def normal(v):
    n=math.sqrt(sum(x*x for x in v))
    return tuple(x/n for x in v) if n>1e-8 else (0.,0.,1.)
def projection(nx,ny,nz):
    gn=normal((nx,ny,nz))
    grade=math.hypot(gn[0],gn[1])/max(.0001,gn[2])
    a=tuple(math.sqrt(x*x+EPSILON*EPSILON)-EPSILON for x in gn)
    return smooth(.16,.38,grade),tuple(x/sum(a) for x in a)
def gradient(normal_map,axis):
    x,y,z=normal_map;d=max(.18,z)
    return ((0.,x/d,y/d) if axis=="X" else (x/d,0.,y/d) if axis=="Y" else (x/d,y/d,0.))
def terrain_tangent(gn):
    tx=normal((1.,0.,-gn[0]/max(.0001,gn[2])))
    ty=normal((gn[1]*tx[2]-gn[2]*tx[1],gn[2]*tx[0]-gn[0]*tx[2],gn[0]*tx[1]-gn[1]*tx[0]))
    return tx,ty
def projected_normal(gn,maps):
    gn=normal(gn);mix,weights=projection(*gn);tx,ty=terrain_tangent(gn)
    g=tuple(sum(weights[i]*gradient(maps[i],axis)[j] for i,axis in enumerate("XYZ")) for j in range(3))
    return normal((sum(g[i]*tx[i] for i in range(3)),sum(g[i]*ty[i] for i in range(3)),1.))
def build_hlsl():
    code=BASELINE
    prefix="""// Smooth actual native vertex normal is explicitly vertex-interpolated.
// No face-derivative direction, axis-sign flip, or fake displacement.
float n2=dot(GeometryNormal,GeometryNormal);
float3 gn=n2>1.e-8?GeometryNormal*rsqrt(n2):float3(0.,0.,1.);
float grade=length(gn.xy)/max(.0001,gn.z);
float projectionMix=smoothstep(.16,.38,grade);
// Continuous projected areas; differentiable around component sign changes.
float3 axisA=sqrt(gn*gn+.000225)-.015;
float3 axisW=axisA/max(.00001,axisA.x+axisA.y+axisA.z);
float3 tx=normalize(float3(1.,0.,-gn.x/max(.0001,gn.z)));
float3 ty=normalize(cross(gn,tx));
float3 Pm=WorldCm*.01;
// Real projected pixel footprints, never take derivatives of a sign flip
// or slope-selected coordinate. Derivatives do not choose material weights.
float3 PX=ddx(Pm), PY=ddy(Pm);
"""
    code=code.replace("float m=saturate",prefix+"float m=saturate",1)
    for name in PROJECTED:
        scale=1./STEEP_TILE_METRES[name]
        old=f"float3 {name}P={name}ORH.SampleGrad(SoilORHSampler,{name}UV,ddx({name}UV),ddy({name}UV)).rgb;"
        assert code.count(old)==1
        extra=[]
        for axis,swizzle in (("X","yz"),("Y","xz"),("Z","xy")):
            u=f"{name}{axis}";extra += [f"float2 {u}=Pm.{swizzle}*{scale:.9f};",
                f"float3 {u}B={name}Base.SampleGrad(SoilBaseSampler,{u},PX.{swizzle}*{scale:.9f},PY.{swizzle}*{scale:.9f}).rgb;",
                f"float3 {u}P={name}ORH.SampleGrad(SoilORHSampler,{u},PX.{swizzle}*{scale:.9f},PY.{swizzle}*{scale:.9f}).rgb;",
                f"float3 {u}N=UnpackNormalMap({name}Normal.SampleGrad(SoilNormalSampler,{u},PX.{swizzle}*{scale:.9f},PY.{swizzle}*{scale:.9f})).xyz;"]
        extra += [f"float3 {name}ProjB={name}XB*axisW.x+{name}YB*axisW.y+{name}ZB*axisW.z;",
                  f"float3 {name}ProjP={name}XP*axisW.x+{name}YP*axisW.y+{name}ZP*axisW.z;",
                  f"float3 {name}GX=float3(0.,{name}XN.xy)/max(.18,{name}XN.z);",
                  f"float3 {name}GY=float3({name}YN.x,0.,{name}YN.y)/max(.18,{name}YN.z);",
                  f"float3 {name}GZ=float3({name}ZN.xy,0.)/max(.18,{name}ZN.z);",
                  f"float3 {name}G={name}GX*axisW.x+{name}GY*axisW.y+{name}GZ*axisW.z;",
                  f"float3 {name}ProjN=normalize(float3(dot({name}G,tx),dot({name}G,ty),1.));",
                  # Flat uses exact original UV, authored scan scale, and source
                  # normal. A smooth continuous grade transition changes only
                  # selected rock/moss visual projection; no coordinate warp.
                  f"{name}B=lerp({name}B,{name}ProjB,projectionMix);",
                  f"{name}P=lerp({name}P,{name}ProjP,projectionMix);",
                  f"{name}N=lerp({name}N,{name}ProjN,projectionMix);"]
        code=code.replace(old,old+"\n"+"\n".join(extra),1)
    return code
HLSL=build_hlsl()

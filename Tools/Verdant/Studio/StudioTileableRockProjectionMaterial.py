"""Rock-only continuous triplanar stochastic sample mapping.

Exact 3 m source texel scale, deterministic signed triangle cells, no tint,
no geometry displacement. Native shader/material/render is not qualified.
"""
from StudioTileableRockMaterial import HLSL as BASELINE,PARAMS,LAYERS,TILE_METRES
import math

ROCK_TILE_METRES=3.
EPSILON=.015
MASK=0xffffffff
SALTS=(0x0b5a2d31,0x7c9f412d,0x39d85e61)

def lattice(uv):
    x,y=uv;i,j=math.floor(x),math.floor(y);a,b=x-i,y-j
    if a+b<=1:
        vertices=((i,j),(i+1,j),(i,j+1));w=(1-a-b,a,b)
    else:
        vertices=((i+1,j+1),(i+1,j),(i,j+1));w=(a+b-1,1-b,1-a)
    w=tuple(max(0.,v)**2 for v in w);total=sum(w)
    return tuple(zip(vertices,(v/total for v in w)))

def hash_vertex(vertex,plane):
    x,y=vertex;h=((x&MASK)*0x9e3779b1^(y&MASK)*0x85ebca77^SALTS[plane])&MASK
    h=(h^(h>>16))*0x7feb352d&MASK
    h=(h^(h>>15))*0x846ca68b&MASK
    return (h^(h>>16))&MASK

def rotate(v,r):
    x,y=v;return ((x,y),(-y,x),(-x,-y),(y,-x))[r%4]

def inverse_rotate(v,r):return rotate(v,-r)

def coordinates(uv,vertex,plane):
    h=hash_vertex(vertex,plane);r=h&3;u=rotate(uv,r)
    return (u[0]+((h>>8)&1023)/1024.,u[1]+((h>>18)&1023)/1024.),r

def sample_plane(uv,plane,sampler):
    return sum(w*sampler(coordinates(uv,v,plane)[0]) for v,w in lattice(uv))

def axis_weights(n):
    size=math.sqrt(sum(x*x for x in n))
    if size<=1.e-8:n=(0.,0.,1.);size=1.
    a=tuple(max(0.,math.sqrt((x/size)**2+EPSILON**2)-EPSILON) for x in n)
    return tuple(x/sum(a) for x in a)

BASELINE_ROCK_BLOCK="\n".join(line for line in BASELINE.splitlines() if line.startswith(("float2 RockUV=","float3 RockB=","float3 RockN=","float3 RockP=")))
assert BASELINE.count(BASELINE_ROCK_BLOCK)==1 and len(BASELINE_ROCK_BLOCK.splitlines())==4

def build_projection():
    """One shared transform and blend for all texture channels at each vertex."""
    out=[
        "// Exact source scale; continuous signed triangular lattice. Actual vertex normal, not pixel normal.",
        "float n2Rock=dot(GeometryNormal,GeometryNormal);",
        "float3 RockGN=n2Rock>1.e-8?GeometryNormal*rsqrt(n2Rock):float3(0.,0.,1.);",
        "float3 RockAxisA=max(0.,sqrt(RockGN*RockGN+.000225)-.015);",
        "float3 RockAxisW=RockAxisA/max(.00001,RockAxisA.x+RockAxisA.y+RockAxisA.z);",
        "float3 RockTX=normalize(float3(1.,0.,-RockGN.x/max(.0001,RockGN.z)));",
        "float3 RockTY=normalize(cross(RockGN,RockTX));",
        "float3 RockUV3=WorldCm*(.01/3.0);",
        "// Derivatives taken before random vertex selection; rotate same footprint for all PBR maps.",
        "float3 RockPX=ddx(RockUV3), RockPY=ddy(RockUV3);",
    ]
    for ai,(axis,swizzle) in enumerate((("X","yz"),("Y","xz"),("Z","xy"))):
        p="Rock"+axis
        out += [
          f"float2 {p}UV=RockUV3.{swizzle};",
          f"int2 {p}Cell=int2(floor({p}UV));",
          f"float2 {p}F=frac({p}UV);",
          f"bool {p}Lower={p}F.x+{p}F.y<=1.;",
          f"int2 {p}ID0={p}Cell+({p}Lower?int2(0,0):int2(1,1));",
          f"int2 {p}ID1={p}Cell+int2(1,0), {p}ID2={p}Cell+int2(0,1);",
          f"float3 {p}W={p}Lower?float3(1.-{p}F.x-{p}F.y,{p}F):float3({p}F.x+{p}F.y-1.,1.-{p}F.y,1.-{p}F.x);",
          f"{p}W=max({p}W,0.); {p}W*={p}W; {p}W/=max(1.e-6,{p}W.x+{p}W.y+{p}W.z);",
          f"float3 {p}B=0., {p}P=0.; float2 {p}Gradient=0.;",
        ]
        for k,component in enumerate("xyz"):
            q=p+str(k);v=p+"ID"+str(k);w=p+"W."+component
            out += [
              f"uint {q}Hash=asuint({v}.x)*0x9e3779b1u^asuint({v}.y)*0x85ebca77u^0x{SALTS[ai]:08x}u;",
              f"{q}Hash^={q}Hash>>16; {q}Hash*=0x7feb352du; {q}Hash^={q}Hash>>15; {q}Hash*=0x846ca68bu; {q}Hash^={q}Hash>>16;",
              f"uint {q}R={q}Hash&3u;",
              f"float {q}C={q}R==0u?1.:({q}R==2u?-1.:0.);",
              f"float {q}S={q}R==1u?1.:({q}R==3u?-1.:0.);",
              f"float2 {q}Row0=float2({q}C,-{q}S), {q}Row1=float2({q}S,{q}C);",
              f"float2 {q}Shift=float2(({q}Hash>>8)&1023u,({q}Hash>>18)&1023u)/1024.;",
              f"float2 {q}UV=float2(dot({q}Row0,{p}UV),dot({q}Row1,{p}UV))+{q}Shift;",
              f"float2 {q}DX=float2(dot({q}Row0,RockPX.{swizzle}),dot({q}Row1,RockPX.{swizzle}));",
              f"float2 {q}DY=float2(dot({q}Row0,RockPY.{swizzle}),dot({q}Row1,RockPY.{swizzle}));",
              f"{p}B+={w}*RockBase.SampleGrad(SoilBaseSampler,{q}UV,{q}DX,{q}DY).rgb;",
              f"{p}P+={w}*RockORH.SampleGrad(SoilORHSampler,{q}UV,{q}DX,{q}DY).rgb;",
              f"float3 {q}N=UnpackNormalMap(RockNormal.SampleGrad(SoilNormalSampler,{q}UV,{q}DX,{q}DY)).xyz;",
              f"float2 {q}G={q}N.xy/max(.18,{q}N.z);",
              # R transpose maps the sampled tangent normal gradient back to the physical projection plane.
              f"{p}Gradient+={w}*float2(dot({q}G,float2({q}C,{q}S)),dot({q}G,float2(-{q}S,{q}C)));",
            ]
    out += [
      "float3 RockB=RockXB*RockAxisW.x+RockYB*RockAxisW.y+RockZB*RockAxisW.z;",
      "float3 RockP=RockXP*RockAxisW.x+RockYP*RockAxisW.y+RockZP*RockAxisW.z;",
      "float3 RockG=float3(0.,RockXGradient)*RockAxisW.x+float3(RockYGradient.x,0.,RockYGradient.y)*RockAxisW.y+float3(RockZGradient,0.)*RockAxisW.z;",
      "float3 RockN=normalize(float3(dot(RockG,RockTX),dot(RockG,RockTY),1.));",
    ]
    return "\n".join(out)

PROJECTION_BLOCK=build_projection()
HLSL=BASELINE.replace(BASELINE_ROCK_BLOCK,PROJECTION_BLOCK,1)

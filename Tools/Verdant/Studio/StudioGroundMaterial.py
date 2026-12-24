"""Deterministic PBR blend for a custom physical procedural mesh.

Vertex color is data, never painted color. UV0 is world XY / 2m.
Height is source relative height, not a calibrated collision displacement.
No Landscape material nodes or legacy procedural tint are used.
"""
import math

LAYERS = ("Soil","Moss","Leaf","Needle","Rock")
TILE_METRES = {"Soil":2.0,"Moss":3.001,"Leaf":1.260,"Needle":2.0,"Rock":5.5}
HEIGHT_BLEND=.82
PARAMS={"StudioBlendStrength":1.,"StudioHeightBlend":HEIGHT_BLEND,"StudioWetResponse":1.}

def sat(x): return max(0.,min(1.,x))
def smooth(a,b,x):
    t=sat((x-a)/(b-a))
    return t*t*(3.-2.*t)

def coverage(moisture,canopy,rock,exposure,strength=1.):
    m,c,r,e=map(sat,(moisture,canopy,rock,exposure))
    stone=smooth(.22,.80,r*(.86+.14*e))*sat(strength)
    rem=1.-stone
    moss=rem*smooth(.28,.80,m)*smooth(.20,.84,c)*(.72+.28*(1.-e))*sat(strength)
    rem-=moss
    duff=rem*smooth(.14,.78,c)*(1.-.68*e)*sat(strength)
    # Canopy is not species identity. These are two real duff textures,
    # selected by moisture/exposure, never a claim about tree species.
    needle=sat(.62-.38*m+.16*e)
    return (rem-duff,moss,duff*(1.-needle),duff*needle,stone)

def height_weights(weights,heights,strength=HEIGHT_BLEND):
    if len(weights)!=5 or len(heights)!=5 or not all(math.isfinite(x) for x in (*weights,*heights,strength)):
        raise ValueError("invalid surface weights")
    if any(x<0 for x in weights) or not math.isclose(sum(weights),1.,abs_tol=1e-8):
        raise ValueError("invalid normalized habitat coverage")
    height=tuple(map(sat,heights))
    mean=sum(w*h for w,h in zip(weights,height))
    influence=sat(strength)
    weighted=[w*max(.08,1.+2.*influence*(h-mean)) for w,h in zip(weights,height)]
    total=sum(weighted)
    # At least one positive normalized habitat weight always exists.
    return tuple(w/total for w in weighted)

def wetting(moisture,exposure,rockweight,response=1.):
    water=sat(moisture)*(1.-.65*sat(exposure))*sat(response)
    return (1.-.22*water*(1.-.65*sat(rockweight)),.16*water*(1.-.50*sat(rockweight)))

def build_hlsl():
    code=["// Studio custom procedural mesh: source PBR, no Landscape or stock tint.",
          "float m=saturate(Moisture), c=saturate(Canopy), r=saturate(Rock), e=saturate(Exposure);",
          "float strength=saturate(StudioBlendStrength);",
          "float rockWeight=smoothstep(.22,.80,r*(.86+.14*e))*strength;",
          "float rem=1.-rockWeight;",
          "float mossWeight=rem*smoothstep(.28,.80,m)*smoothstep(.20,.84,c)*(.72+.28*(1.-e))*strength;",
          "rem-=mossWeight;",
          "float duff=rem*smoothstep(.14,.78,c)*(1.-.68*e)*strength;",
          "float needle=saturate(.62-.38*m+.16*e);",
          "float SoilW=rem-duff, MossW=mossWeight, LeafW=duff*(1.-needle), NeedleW=duff*needle, RockW=rockWeight;"]
    for name in LAYERS:
        scale=2./TILE_METRES[name]
        code += [f"float2 {name}UV=UV0*{scale:.9f};",
                 # Use three common actual category samplers. All exact source
                 # maps verified wrap and color/data encoding during authoring.
                 f"float3 {name}B={name}Base.SampleGrad(SoilBaseSampler,{name}UV,ddx({name}UV),ddy({name}UV)).rgb;",
                 f"float3 {name}N=UnpackNormalMap({name}Normal.SampleGrad(SoilNormalSampler,{name}UV,ddx({name}UV),ddy({name}UV))).xyz;",
                 f"float3 {name}P={name}ORH.SampleGrad(SoilORHSampler,{name}UV,ddx({name}UV),ddy({name}UV)).rgb;"]
    code += ["float meanHeight="+"+".join(f"{n}W*saturate({n}P.b)" for n in LAYERS)+";",
             "float heightInfluence=saturate(StudioHeightBlend);"]
    code += [f"{n}W*=max(.08,1.+2.*heightInfluence*(saturate({n}P.b)-meanHeight));" for n in LAYERS]
    code += ["float total=max(1e-6,"+"+".join(f"{n}W" for n in LAYERS)+");"]
    code += [f"{n}W/=total;" for n in LAYERS]
    code += ["float3 base="+"+".join(f"{n}B*{n}W" for n in LAYERS)+";",
             "float3 normal="+"+".join(f"{n}N*{n}W" for n in LAYERS)+";",
             "float rough="+"+".join(f"{n}P.g*{n}W" for n in LAYERS)+";",
             "float ao="+"+".join(f"{n}P.r*{n}W" for n in LAYERS)+";",
             "float wet=m*(1.-.65*e)*saturate(StudioWetResponse);",
             "float wetDiffuse=1.-.22*wet*(1.-.65*RockW);",
             "SurfaceNormal=normalize(float3(normal.xy,max(.10,normal.z)));",
             "SurfaceRough=clamp(rough-.16*wet*(1.-.50*RockW),.22,.98);",
             "SurfaceAO=saturate(ao);",
             "return saturate(base*wetDiffuse);"]
    return "\n".join(code)+"\n"

HLSL=build_hlsl()

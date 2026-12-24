"""Six physically sourced surface roles, stable spatial habitat blend, no tint."""
import math
from StudioGroundMaterial import sat,smooth
LAYERS=("Soil","MossLitter","Leaf","Needle","Rock","GreenMoss")
TILE_METRES={"Soil":2.,"MossLitter":3.001,"Leaf":1.260,"Needle":2.,"Rock":5.5,"GreenMoss":.45}
PARAMS={"StudioBlendStrength":1.,"StudioHeightBlend":.82,"StudioWetResponse":1.,"StudioGreenMossMax":.60,"StudioMixedLitterMax":.18}
MASK=0xffffffff

def hash01(x,y):
 h=((x&MASK)*0x8da6b343^(y&MASK)*0xd8163841)&MASK
 h^=h>>16;h=(h*0x7feb352d)&MASK;h^=h>>15;h=(h*0x846ca68b)&MASK;h^=h>>16
 return (h&0xffffff)/16777215.
def noise(x,y):
 ix,iy=math.floor(x),math.floor(y);a,b=smooth(0.,1.,x-ix),smooth(0.,1.,y-iy)
 l=hash01(ix,iy)*(1.-a)+hash01(ix+1,iy)*a;r=hash01(ix,iy+1)*(1.-a)+hash01(ix+1,iy+1)*a
 return l*(1.-b)+r*b
def patch(x_m,y_m):return smooth(.25,.77,.72*noise(x_m*.25,y_m*.25)+.28*noise(x_m*.70+37.1,y_m*.70-19.7))
def coverage(moisture,canopy,rock,exposure,x_m,y_m,strength=1.):
 m,c,r,e=map(sat,(moisture,canopy,rock,exposure));strength=sat(strength)
 stone=smooth(.22,.80,r*(.86+.14*e))*strength;rem=1.-stone
 wet=smooth(.38,.84,m)*smooth(.28,.86,c)*(1.-.65*e)
 green=rem*wet*(.08+(PARAMS["StudioGreenMossMax"]-.08)*patch(x_m,y_m))*strength;rem-=green
 mixed=rem*PARAMS["StudioMixedLitterMax"]*smooth(.28,.80,m)*smooth(.20,.84,c)*strength;rem-=mixed
 duff=rem*.73*smooth(.14,.78,c)*(1.-.68*e)*strength
 needle=sat(.54-.40*m+.20*e)
 return (rem-duff,mixed,duff*(1.-needle),duff*needle,stone,green)
def height_weights(weights,heights,strength=.82):
 if len(weights)!=6 or len(heights)!=6 or not all(math.isfinite(v) for v in (*weights,*heights,strength)) or min(weights)<0 or not math.isclose(sum(weights),1.,abs_tol=1e-8):raise ValueError("invalid habitat weights")
 h=[sat(v) for v in heights];mean=sum(w*v for w,v in zip(weights,h));f=[w*max(.65,min(1.35,1.+2.*sat(strength)*(v-mean))) for w,v in zip(weights,h)];total=sum(f)
 return tuple(v/total for v in f)
def hlsl_noise(prefix,coords):
 lines=[f"float2 {prefix}P={coords}; int2 {prefix}C=(int2)floor({prefix}P); float2 {prefix}F=smoothstep(0.,1.,frac({prefix}P));"]
 for dx,dy,label in ((0,0,"00"),(1,0,"10"),(0,1,"01"),(1,1,"11")):
  key=prefix+label;lines += [f"uint {key}=((uint)({prefix}C.x+{dx})*0x8da6b343u)^((uint)({prefix}C.y+{dy})*0xd8163841u);",f"{key}^={key}>>16; {key}*=0x7feb352du; {key}^={key}>>15; {key}*=0x846ca68bu; {key}^={key}>>16; float {key}N=(float)({key}&0xffffffu)/16777215.;"]
 lines += [f"float {prefix}N=lerp(lerp({prefix}00N,{prefix}10N,{prefix}F.x),lerp({prefix}01N,{prefix}11N,{prefix}F.x),{prefix}F.y);"]
 return lines
def build_hlsl():
 code=["// Studio habitat V2: source-scan PBR; separate truly green moss from autumn litter.","float m=saturate(Moisture), c=saturate(Canopy), r=saturate(Rock), e=saturate(Exposure); float strength=saturate(StudioBlendStrength);"]
 code+=hlsl_noise("P1","UV0*.5");code+=hlsl_noise("P2","UV0*1.4+float2(37.1,-19.7)")
 code += ["float patch=smoothstep(.25,.77,.72*P1N+.28*P2N);", "float RockW=smoothstep(.22,.80,r*(.86+.14*e))*strength; float rem=1.-RockW;", "float wetHab=smoothstep(.38,.84,m)*smoothstep(.28,.86,c)*(1.-.65*e);", "float GreenMossW=rem*wetHab*(.08+(clamp(StudioGreenMossMax,.08,.60)-.08)*patch)*strength; rem-=GreenMossW;", "float MossLitterW=rem*clamp(StudioMixedLitterMax,0.,.18)*smoothstep(.28,.80,m)*smoothstep(.20,.84,c)*strength; rem-=MossLitterW;", "float duff=rem*.73*smoothstep(.14,.78,c)*(1.-.68*e)*strength; float needle=saturate(.54-.40*m+.20*e);", "float SoilW=rem-duff, LeafW=duff*(1.-needle), NeedleW=duff*needle;"]
 for n in LAYERS:
  scale=2./TILE_METRES[n]
  code += [f"float2 {n}UV=UV0*{scale:.9f};",f"float3 {n}B={n}Base.SampleGrad(SoilBaseSampler,{n}UV,ddx({n}UV),ddy({n}UV)).rgb;",f"float3 {n}N=UnpackNormalMap({n}Normal.SampleGrad(SoilNormalSampler,{n}UV,ddx({n}UV),ddy({n}UV))).xyz;",f"float3 {n}P={n}ORH.SampleGrad(SoilORHSampler,{n}UV,ddx({n}UV),ddy({n}UV)).rgb;"]
 code += ["float meanHeight="+"+".join(f"{n}W*saturate({n}P.b)" for n in LAYERS)+";","float heightInfluence=saturate(StudioHeightBlend);"]
 code += [f"{n}W*=clamp(1.+2.*heightInfluence*(saturate({n}P.b)-meanHeight),.65,1.35);" for n in LAYERS]
 code += ["float total=max(1e-6,"+"+".join(f"{n}W" for n in LAYERS)+");"]+[f"{n}W/=total;" for n in LAYERS]
 code += ["float3 base="+"+".join(f"{n}B*{n}W" for n in LAYERS)+";", "float3 normal="+"+".join(f"{n}N*{n}W" for n in LAYERS)+";", "float rough="+"+".join(f"{n}P.g*{n}W" for n in LAYERS)+";", "float ao="+"+".join(f"{n}P.r*{n}W" for n in LAYERS)+";", "float wet=m*(1.-.65*e)*saturate(StudioWetResponse); float wetDiffuse=1.-.22*wet*(1.-.65*RockW);", "SurfaceNormal=normalize(float3(normal.xy,max(.10,normal.z)));", "SurfaceRough=clamp(rough-.16*wet*(1.-.50*RockW),.22,.98);", "SurfaceAO=saturate(ao);", "return saturate(base*wetDiffuse);"]
 return "\n".join(code)+"\n"
HLSL=build_hlsl()

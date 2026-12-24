"""V1-preserving PBR: genuine moss colonies and coherent dry rock patches."""
from StudioGroundMaterial import coverage as baseline_coverage,height_weights as baseline_height,LAYERS as OLD,TILE_METRES as OLD_TILES,HLSL as BASE
from StudioGroundEcology import noise,hlsl_noise
from StudioGroundMaterial import smooth,sat
LAYERS=("Soil","MossLitter","Leaf","Needle","Rock","GreenMoss")
TILE_METRES={"Soil":2.,"MossLitter":3.001,"Leaf":1.260,"Needle":2.,"Rock":5.5,"GreenMoss":.45}
PARAMS={"StudioBlendStrength":1.,"StudioHeightBlend":.82,"StudioWetResponse":1.,"StudioGreenMossMax":.94,"StudioRockPatchMax":.30,"StudioWeightDebug":0.}
def role_weights(m,c,r,e,x,y,h,debug=0):
    # V1 weights and actual source height treatment remain exactly the same.
    w=list(baseline_height(baseline_coverage(m,c,r,e),h[:5]))
    raw=.72*noise(x*.25,y*.25)+.28*noise(x*.70+37.1,y*.70-19.7)
    rock_raw=.72*noise(x*.19+78.4,y*.19-31.5)+.28*noise(x*.53-9.1,y*.53+73.7)
    # RockPotential already encodes true slope, exposure and moisture.
    rock=.30*smooth(.20,.55,r)*smooth(.36,.70,e)*(1.-smooth(.22,.55,m))*smooth(.46,.62,rock_raw)
    w=[v*(1.-rock) for v in w];w[4]+=rock
    # Not a region-wide crossfade: narrow patch-edge transition; cores use
    # nearly pure actual moss, outside patches exactly retains scanned V1.
    wet=smooth(.55,.90,m)*smooth(.40,.86,c)*(1.-.60*e)
    green=.94*wet*smooth(.50,.64,raw)
    w=[v*(1.-green) for v in w]+[green]
    return tuple(w)
def hlsl():
    # Rename only old mixed forest-litter role (actual same texture inputs).
    code=BASE.replace("Moss","MossLitter").splitlines()
    at=next(i for i,l in enumerate(code) if l.startswith("float meanHeight="))
    code[at:at]=[
        "float2 GreenMossUV=UV0*4.444444444;",
        "float3 GreenMossB=GreenMossBase.SampleGrad(SoilBaseSampler,GreenMossUV,ddx(GreenMossUV),ddy(GreenMossUV)).rgb;",
        "float3 GreenMossN=UnpackNormalMap(GreenMossNormal.SampleGrad(SoilNormalSampler,GreenMossUV,ddx(GreenMossUV),ddy(GreenMossUV))).xyz;",
        "float3 GreenMossP=GreenMossORH.SampleGrad(SoilORHSampler,GreenMossUV,ddx(GreenMossUV),ddy(GreenMossUV)).rgb;"]
    at=next(i for i,l in enumerate(code) if l.startswith("float3 base="))
    patch=hlsl_noise("M1","UV0*.5")+hlsl_noise("M2","UV0*1.4+float2(37.1,-19.7)")+hlsl_noise("R1","UV0*.38+float2(78.4,-31.5)")+hlsl_noise("R2","UV0*1.06+float2(-9.1,73.7)")
    patch += ["float rockPatch=clamp(StudioRockPatchMax,0.,.30)*smoothstep(.20,.55,r)*smoothstep(.36,.70,e)*(1.-smoothstep(.22,.55,m))*smoothstep(.46,.62,.72*R1N+.28*R2N);",
              "float greenPatch=clamp(StudioGreenMossMax,0.,.94)*smoothstep(.55,.90,m)*smoothstep(.40,.86,c)*(1.-.60*e)*smoothstep(.50,.64,.72*M1N+.28*M2N);"]
    patch += [f"{n}W*=(1.-rockPatch);" for n in LAYERS[:5]]+["RockW+=rockPatch;"]
    patch += [f"{n}W*=(1.-greenPatch);" for n in LAYERS[:5]]+["float GreenMossW=greenPatch;"]
    code[at:at]=patch
    for prefix,suffix in (("float3 base=","B"),("float3 normal=","N"),("float rough=","P.g"),("float ao=","P.r")):
        i=next(j for j,l in enumerate(code) if l.startswith(prefix));code[i]=code[i].rstrip(";")+f"+GreenMoss{suffix}*GreenMossW;"
    i=next(i for i,l in enumerate(code) if l.startswith("return saturate(base"))
    code[i:i]=["// Diagnostic material instances ONLY. BaseColor role weights; inspect BaseColor buffer, never ordinary lit pixels as numeric weights.",
               "if(StudioWeightDebug>.5 && StudioWeightDebug<1.5)return float3(SoilW,MossLitterW,LeafW);",
               "if(StudioWeightDebug>1.5)return float3(NeedleW,RockW,GreenMossW);"]
    return "\n".join(code)+"\n"
HLSL=hlsl()

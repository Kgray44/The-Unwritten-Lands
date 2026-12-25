"""Hanami spring visual study: actual CC0 Ground037 overgrown soil (2.10 m tile).
The ground photograph is not geometry, grass population, or new moisture data.
Preserve the source PBR height/normal renderer, real rock, no color gain.
"""
from StudioGroundMaterial import coverage,height_weights,smooth,sat
from StudioDuffBedsMaterial import noise
from StudioGroundEcologyV3 import HLSL as SOURCE,PARAMS as OLD
PARAMS={**OLD,"StudioGreenMossMax":.42,"StudioRockPatchMax":.20,"StudioSpringCoverMax":.88}
def weights(m,c,r,e,x,y,h):
    m,c,r,e=map(sat,(m,c,r,e));w=list(height_weights(coverage(m,c,r,e),h[:5]))
    # Overgrown moist earth on non-rock open/mid-canopy habitat; photographed
    # small vegetation complements (never substitutes) actual rooted grasses.
    patch=.75*noise(x+19.5,y-47.2,3.3)+.25*noise(x-21.,y+7.,.9)
    turf=smooth(.28,.64,m)*(1-smooth(.50,.85,c))*(1-smooth(.23,.64,r))*(.55+.45*smooth(.20,.65,e))*smooth(.24,.58,patch)*PARAMS["StudioSpringCoverMax"]
    soil=w[0]*turf;mix=w[1]*turf*.40*(1-smooth(.35,.70,h[1]))
    w[0]-=soil;w[1]-=mix
    moss=PARAMS["StudioGreenMossMax"]*smooth(.48,.82,m)*smooth(.28,.68,c)*(1-smooth(.22,.64,r))*(1-.55*e)*smooth(.30,.58,noise(x+53.1,y-8.7,2.0))
    mg=w[0]*moss;w[0]-=mg
    rock=PARAMS["StudioRockPatchMax"]*smooth(.20,.55,r)*smooth(.36,.70,e)*(1-smooth(.22,.55,m))*smooth(.46,.62,noise(x+73.4,y-13.7,2.5))
    w.extend([mg,soil+mix])
    w=[v*(1-rock) for v in w];w[4]+=rock
    return tuple(w)
NEW="""struct SpringField {
float hashCell(int2 p) { uint h=uint(p.x)*0x9e3779b9u+uint(p.y)*0x85ebca6bu+0x61c88647u; h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;return float(h&0xffffffu)/16777215.; }
float noiseCell(float2 p,float scale) { p/=scale;int2 i=int2(floor(p));float2 f=smoothstep(0.,1.,frac(p));return lerp(lerp(hashCell(i),hashCell(i+int2(1,0)),f.x),lerp(hashCell(i+int2(0,1)),hashCell(i+int2(1,1)),f.x),f.y); }
}; SpringField field;
float2 metres=UV0*2.;
float patch=.75*field.noiseCell(metres+float2(19.5,-47.2),3.3)+.25*field.noiseCell(metres+float2(-21.,7.),.9);
float turf=smoothstep(.28,.64,m)*(1.-smoothstep(.50,.85,c))*(1.-smoothstep(.23,.64,r))*(.55+.45*smoothstep(.20,.65,e))*smoothstep(.24,.58,patch)*clamp(StudioSpringCoverMax,0.,.88);
float soil=SoilW*turf, mixed=MossLitterW*turf*.40*(1.-smoothstep(.35,.70,MossLitterP.b));
SoilW-=soil; MossLitterW-=mixed; float SpringCoverW=soil+mixed;
float moss=clamp(StudioGreenMossMax,0.,.42)*smoothstep(.48,.82,m)*smoothstep(.28,.68,c)*(1.-smoothstep(.22,.64,r))*(1.-.55*e)*smoothstep(.30,.58,field.noiseCell(metres+float2(53.1,-8.7),2.0));
float GreenMossW=SoilW*moss; SoilW-=GreenMossW;
float rockPatch=clamp(StudioRockPatchMax,0.,.20)*smoothstep(.20,.55,r)*smoothstep(.36,.70,e)*(1.-smoothstep(.22,.55,m))*smoothstep(.46,.62,field.noiseCell(metres+float2(73.4,-13.7),2.5));
SoilW*=1.-rockPatch; MossLitterW*=1.-rockPatch; LeafW*=1.-rockPatch; NeedleW*=1.-rockPatch; RockW=RockW*(1.-rockPatch)+rockPatch; GreenMossW*=1.-rockPatch; SpringCoverW*=1.-rockPatch;
float2 SpringCoverUV=UV0*0.952380952;
float3 SpringCoverB=SpringCoverBase.SampleGrad(SoilBaseSampler,SpringCoverUV,ddx(SpringCoverUV),ddy(SpringCoverUV)).rgb;
float3 SpringCoverN=UnpackNormalMap(SpringCoverNormal.SampleGrad(SoilNormalSampler,SpringCoverUV,ddx(SpringCoverUV),ddy(SpringCoverUV))).xyz;
float3 SpringCoverP=SpringCoverORH.SampleGrad(SoilORHSampler,SpringCoverUV,ddx(SpringCoverUV),ddy(SpringCoverUV)).rgb;""".splitlines()
def build():
    code=SOURCE.replace("RockUV=UV0*0.363636364","RockUV=UV0*0.666666667").splitlines()
    start=code.index("RockW/=total;")+1;end=next(i for i,v in enumerate(code) if v.startswith("float3 base="))
    code[start:end]=NEW
    for prefix,suffix in (("float3 base=","B"),("float3 normal=","N"),("float rough=","P.g"),("float ao=","P.r")):
        i=next(j for j,l in enumerate(code) if l.startswith(prefix));code[i]=code[i].rstrip(";")+f"+SpringCover{suffix}*SpringCoverW;"
    # Diagnostic-only third output: actual role weight (not plant count).
    i=next(i for i,v in enumerate(code) if v.startswith("return saturate(base"))
    code.insert(i,"if(StudioWeightDebug>2.5 && StudioWeightDebug<3.5)return float3(SpringCoverW,GreenMossW,RockW);")
    return "\n".join(code)+"\n"
HLSL=build()

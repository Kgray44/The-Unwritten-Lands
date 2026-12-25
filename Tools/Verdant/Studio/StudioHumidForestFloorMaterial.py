"""Authentic humid woodland ground composition, not a color/lighting override.
The old MossLitter slot is photographed forest_leaves_02, not green moss.
The darkest actual leaf source is leaves_forest_ground. Reassign habitat
coverage to coherent litter beds; retain mineral and needle openings, actual
Moss001 micro-pockets and qualified seamless 3m rock. No physical displacement.
"""
from StudioGroundMaterial import coverage,height_weights,smooth,sat
from StudioDuffBedsMaterial import noise
from StudioGroundEcologyV3 import HLSL as SOURCE,LAYERS,PARAMS as OLD,TILE_METRES as PRIOR_TILES
import math
PARAMS={**OLD,"StudioGreenMossMax":.42,"StudioRockPatchMax":.20}
TILE_METRES={**PRIOR_TILES,"Rock":3.0}

def role_weights(m,c,r,e,x,y,h):
    m,c,r,e=map(sat,(m,c,r,e));w=list(height_weights(coverage(m,c,r,e),h[:5]))
    humid=smooth(.25,.64,m)*(.45+.55*smooth(.10,.55,c))*(1-.24*e)
    bed=.76*noise(x+31.2,y-17.8,2.2)+.24*noise(x-12.7,y+24.1,.55)
    leaf=smooth(.25,.51,bed)
    soil=w[0]*.91*humid*(.72+.28*leaf)
    needle=w[3]*.65*humid
    mixed=w[1]*.30*humid*leaf
    w[0]-=soil;w[3]-=needle;w[1]-=mixed
    mass=soil+needle+mixed;choose=.55+.42*leaf
    w[2]+=mass*choose;w[1]+=mass*(1.-choose)
    # Independent broad and fine colonies, never a continuous moss sheet.
    shelter=smooth(.48,.82,m)*smooth(.28,.68,c)*(1.-smooth(.22,.64,r))*(1.-.55*e)
    macro=.73*noise(x+53.1,y-8.7,2.0)+.27*noise(x-11.9,y+81.3,.73)
    detail=.72*noise(x-18.2,y+7.6,.34)+.28*noise(x+12.5,y-43.1,.17)
    colony=smooth(.30,.58,macro)*smooth(.32,.60,detail)
    # Preserve dark leaf cores and protruding litter. Take only mineral and
    # low mixed-litter support, not every organic layer or the rock weight.
    green=PARAMS["StudioGreenMossMax"]*shelter*colony
    soilgreen=w[0]*green;mixgreen=w[1]*green*(1-.80*smooth(.30,.60,h[1]))
    w[0]-=soilgreen;w[1]-=mixgreen;w.append(soilgreen+mixgreen)
    rock=PARAMS["StudioRockPatchMax"]*smooth(.20,.55,r)*smooth(.36,.70,e)*(1.-smooth(.22,.55,m))*smooth(.46,.62,noise(x+73.4,y-13.7,2.5))
    for i in range(6):w[i]*=1-rock
    w[4]+=rock
    return tuple(w)

def hlsl():
    # V3 provides exact established custom input and output graph. Keep the
    # first source samples + V1 texture height mix, replace only role weights.
    code=SOURCE.replace("RockUV=UV0*0.363636364","RockUV=UV0*0.666666667").splitlines()
    end=next(i for i,v in enumerate(code) if v.startswith("float3 base="))
    # Find exact normalized final V1 weight before the generated patch.
    start=next(i for i,v in enumerate(code) if v=="RockW/=total;")+1
    code[start:end]=NEW
    return "\n".join(code)+"\n"
NEW="""struct HumidField {
float hashCell(int2 p) { uint h=uint(p.x)*0x9e3779b9u+uint(p.y)*0x85ebca6bu+0x61c88647u; h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;return float(h&0xffffffu)/16777215.; }
float noiseCell(float2 p,float scale) {p/=scale; int2 i=int2(floor(p)); float2 f=smoothstep(0.,1.,frac(p)); return lerp(lerp(hashCell(i),hashCell(i+int2(1,0)),f.x),lerp(hashCell(i+int2(0,1)),hashCell(i+int2(1,1)),f.x),f.y);}
}; HumidField field;
float2 metres=UV0*2.;
float humid=smoothstep(.25,.64,m)*(.45+.55*smoothstep(.10,.55,c))*(1.-.24*e);
float bed=.76*field.noiseCell(metres+float2(31.2,-17.8),2.2)+.24*field.noiseCell(metres+float2(-12.7,24.1),.55);
float leaf=smoothstep(.25,.51,bed);
float soil=SoilW*.91*humid*(.72+.28*leaf), needleTransfer=NeedleW*.65*humid, mixed=MossLitterW*.30*humid*leaf;
SoilW-=soil; NeedleW-=needleTransfer; MossLitterW-=mixed;
float mass=soil+needleTransfer+mixed, choose=.55+.42*leaf;
LeafW+=mass*choose; MossLitterW+=mass*(1.-choose);
float shelter=smoothstep(.48,.82,m)*smoothstep(.28,.68,c)*(1.-smoothstep(.22,.64,r))*(1.-.55*e);
float macro=.73*field.noiseCell(metres+float2(53.1,-8.7),2.0)+.27*field.noiseCell(metres+float2(-11.9,81.3),.73);
float detail=.72*field.noiseCell(metres+float2(-18.2,7.6),.34)+.28*field.noiseCell(metres+float2(12.5,-43.1),.17);
float colony=smoothstep(.30,.58,macro)*smoothstep(.32,.60,detail);
float green=clamp(StudioGreenMossMax,0.,.42)*shelter*colony;
float soilgreen=SoilW*green, mixgreen=MossLitterW*green*(1.-.80*smoothstep(.30,.60,MossLitterP.b));
SoilW-=soilgreen; MossLitterW-=mixgreen; float GreenMossW=soilgreen+mixgreen;
float rockPatch=clamp(StudioRockPatchMax,0.,.20)*smoothstep(.20,.55,r)*smoothstep(.36,.70,e)*(1.-smoothstep(.22,.55,m))*smoothstep(.46,.62,field.noiseCell(metres+float2(73.4,-13.7),2.5));
SoilW*=1.-rockPatch; MossLitterW*=1.-rockPatch; LeafW*=1.-rockPatch; NeedleW*=1.-rockPatch; RockW=RockW*(1.-rockPatch)+rockPatch; GreenMossW*=1.-rockPatch;""".splitlines()
assert SOURCE.count("RockUV=UV0*0.363636364")==1
HLSL=hlsl()

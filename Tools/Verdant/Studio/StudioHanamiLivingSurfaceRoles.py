"""Optional existing PBR-role transition; no new colors, textures or geometry.

The exact active ArtOpenSubstrate donor remains the control. Authoring adds a
default-zero scalar only and reuses its existing Grass001 and Moss001
Base/Normal/ORH roles, source sampling and wet response.
"""
import math

def smooth(a,b,x):
    t=min(1.,max(0.,(x-a)/(b-a)))
    return t*t*(3.-2.*t)

def candidate(w,meadow,wood,canopy,rock,moisture,exposure,patch,leaf_h,moss_h,active,open_active=1.):
    values=(*w,meadow,wood,canopy,rock,moisture,exposure,patch,leaf_h,moss_h,active,open_active)
    if len(w)!=8 or abs(sum(w)-1)>1e-7 or any(not math.isfinite(v) or not 0<=v<=1 for v in values):
        raise ValueError("normalized actual/prior physical roles")
    # The pure CPU opportunity already applies dry terrain, real slope,
    # moisture, mapped grass, canopy and bedrock. Retain only hard rejection
    # in material; don't multiply moderately eligible cover a second time.
    prior=.96*open_active*smooth(.12,.72,meadow)*(1-smooth(.30,.68,canopy))*(1-smooth(.40,.72,rock))
    improved=.96*open_active*smooth(.06,.48,meadow)*(1-smooth(.58,.76,canopy))*(1-smooth(.60,.72,rock))
    amount=prior+active*(max(prior,improved)-prior)
    rock_transfer=w[4]*amount*.72*(1-smooth(.28,.55,rock))
    out=[v if i==4 else v*(1-amount) for i,v in enumerate(w)]
    out[4]-=rock_transfer;out[7]+=(1-w[4])*amount+rock_transfer
    # Actual dry-mapped woodland UV weight is mandatory. Humid sheltered
    # pocket only; coarse moss field plus native source microheight competition.
    opportunity=active*smooth(.20,.65,wood)*smooth(.35,.75,moisture)*smooth(.28,.65,canopy)*(1-smooth(.52,.82,exposure))*(1-smooth(.45,.72,rock))*(1-smooth(.25,.60,meadow))
    height=.55+.45*smooth(-.20,.20,moss_h-leaf_h)
    moss=.52*opportunity*smooth(.36,.66,patch)*height
    # Retain at least 48% of existing leaf role even in strongest moss patch;
    # actual litter/soil below source height are sheltered, not repainted.
    change=out[2]*moss+out[1]*moss*.70+out[0]*moss*.55+out[3]*moss*.65
    out[2]*=1-moss;out[1]*=1-.70*moss;out[0]*=1-.55*moss;out[3]*=1-.65*moss
    out[5]+=change
    return tuple(out)

OLD="float OpenArt=.96*saturate(StudioArtOpenSubstrateActive)*smoothstep(.12,.72,saturate(StudioMappedFarSubstrate.x))*(1.-smoothstep(.30,.68,c))*(1.-smoothstep(.40,.72,r));"
NEW=OLD+"""
// Existing UV is the conservative physical dry/open map; consume it once.
float LivingOpen=.96*saturate(StudioArtOpenSubstrateActive)*smoothstep(.06,.48,saturate(StudioMappedFarSubstrate.x))*(1.-smoothstep(.58,.76,c))*(1.-smoothstep(.60,.72,r));
OpenArt=lerp(OpenArt,max(OpenArt,LivingOpen),saturate(StudioLivingSurfaceRolesActive));
"""
MOSS="""// Damp shade moss pockets, authentic pre-existing Moss001 Base/Normal/ORH.
float LivingWood=saturate(StudioLivingSurfaceRolesActive)*smoothstep(.20,.65,saturate(StudioMappedFarSubstrate.y))*smoothstep(.35,.75,m)*smoothstep(.28,.65,c)*(1.-smoothstep(.52,.82,e))*(1.-smoothstep(.45,.72,r))*(1.-smoothstep(.25,.60,saturate(StudioMappedFarSubstrate.x)));
float LivingMossHeight=.55+.45*smoothstep(-.20,.20,saturate(GreenMossP.b)-saturate(LeafP.b));
float LivingMoss=.52*LivingWood*smoothstep(.36,.66,field.noiseCell(metres+float2(53.1,-8.7),2.0))*LivingMossHeight;
float LivingMossTransfer=LeafW*LivingMoss+MossLitterW*LivingMoss*.70+SoilW*LivingMoss*.55+NeedleW*LivingMoss*.65;
LeafW*=1.-LivingMoss; MossLitterW*=1.-.70*LivingMoss; SoilW*=1.-.55*LivingMoss; NeedleW*=1.-.65*LivingMoss;
GreenMossW+=LivingMossTransfer;
"""
def extend_exact_current(code):
    assert code.count(OLD)==1 and code.count("MeadowW+=OpenArtNonRock+OpenArtRock;")==1
    assert "StudioLivingSurfaceRolesActive" not in code and "GreenMossP.b" in code and "LeafP.b" in code
    # Exact current Art/Petal donor reconstruction matches actual fresh graph
    # hashes. It uses this same existing 2m world-space moss pocket, not the
    # earlier EcologyV3 M1N/M2N symbols (which are absent in both donors).
    assert code.count("field.noiseCell(metres+float2(53.1,-8.7),2.0)")==2
    assert code.count("float3 GreenMossB=GreenMossBase.SampleGrad(")==1
    assert code.count("float3 GreenMossP=GreenMossORH.SampleGrad(")==1
    debug="if(StudioWeightDebug>4.5 && StudioWeightDebug<5.5)"
    assert code.count(debug)==1 and "StudioWeightDebug>6.5" not in code
    return code.replace(OLD,NEW,1).replace("MeadowW+=OpenArtNonRock+OpenArtRock;","MeadowW+=OpenArtNonRock+OpenArtRock;\n"+MOSS,1).replace(debug,"if(StudioWeightDebug>6.5 && StudioWeightDebug<7.5)return float3(SpringCoverW,MeadowW,GreenMossW);\n"+debug,1)

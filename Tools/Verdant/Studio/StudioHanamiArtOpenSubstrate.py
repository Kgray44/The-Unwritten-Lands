"""Optional actual Grass001 PBR role transfer for physically mapped dry soil.

Input UV1.x must be the separately qualified HanamiArtOpenSubstrate role.
No new texture, tint, geometry, wet physics or root coverage claim.
The caller must independently author/fresh verify the exact existing current
leaf-corrected graph with this additional scalar default zero.
"""
import math
from StudioGroundMaterial import smooth
def weights(w,opportunity,canopy,rock,active):
    if len(w)!=8 or abs(sum(w)-1)>1e-7 or any(not math.isfinite(v) or not 0<=v<=1 for v in (*w,opportunity,canopy,rock,active)):
        raise ValueError("normalized physical role input")
    # High confidence dry soil only. Preserve bare hard rock and shaded leaf.
    a=.96*active*smooth(.12,.72,opportunity)*(1-smooth(.30,.68,canopy))*(1-smooth(.40,.72,rock))
    # Preserve a rock fraction even on highly eligible soil; existing material
    # RockW is partly habitat potential/height blend, not rock collision.
    rock_transfer=w[4]*a*.72*(1-smooth(.28,.55,rock))
    out=[v if i==4 else v*(1-a) for i,v in enumerate(w)]
    out[4]-=rock_transfer
    out[7]+=(1-w[4])*a+rock_transfer
    return tuple(out)
BLOCK="""// Explicit physical dry-open soil role, no source pigment multiplier.
float OpenArt=.96*saturate(StudioArtOpenSubstrateActive)*smoothstep(.12,.72,saturate(StudioMappedFarSubstrate.x))*(1.-smoothstep(.30,.68,c))*(1.-smoothstep(.40,.72,r));
float OpenArtRock=RockW*OpenArt*.72*(1.-smoothstep(.28,.55,r));
float OpenArtNonRock=(1.-RockW)*OpenArt;
RockW-=OpenArtRock;
SoilW*=1.-OpenArt; MossLitterW*=1.-OpenArt; LeafW*=1.-OpenArt; NeedleW*=1.-OpenArt; GreenMossW*=1.-OpenArt; SpringCoverW*=1.-OpenArt; MeadowW*=1.-OpenArt;
MeadowW+=OpenArtNonRock+OpenArtRock;
"""
def extend_exact_current(code):
    # Use actual fresh-readback custom expression from current leaf-corrected
    # derivative; do not reconstruct or substitute the earlier source master.
    assert code.count("float3 base=")==1 and "StudioArtForestFloorActive" in code and "StudioMappedFarSubstrate" in code and "MeadowBase,SoilBaseSampler" in code
    assert "StudioArtOpenSubstrateActive" not in code
    return code.replace("float3 base=",BLOCK+"float3 base=",1)

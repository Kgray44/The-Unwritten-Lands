"""Explicit art-only genuine dark broadleaf substrate on physically dry woodland.
Existing Poly Haven leaves_forest_ground: authentic broadleaf pigment and 1.26m tile.
No source color multiplier, fake plant coverage, material displacement or world bias.
All PBR roles retain original common base/normal/roughness/AO/height, wet response.
"""
from StudioHanamiRockMossFinish import HLSL as BASE
import math
def smooth(a,b,x):
 t=min(1.,max(0.,(x-a)/(b-a)));return t*t*(3.-2.*t)
def weights(w,woodland,canopy,rock,grass,moisture,patch,heights,active):
 if len(w)!=8 or len(heights)!=4 or abs(sum(w)-1)>1e-7 or any(not math.isfinite(v) or not 0<=v<=1 for v in (*w,woodland,canopy,rock,grass,moisture,patch,*heights,active)):raise ValueError('normalized source role inputs')
 a=.96*active*smooth(.08,.52,woodland)*smooth(.18,.44,canopy)*(1-smooth(.52,.78,rock))*(1-smooth(.66,.92,grass))*(.85+.15*smooth(.24,.64,patch))
 damp=smooth(.30,.78,moisture);p=[.10-.06*damp,.15-.04*damp,.70+.09*damp,.05+.01*damp]
 h=[p[i]*(.70+.60*heights[i]) for i in range(4)];total=sum(h);out=[v if i==4 else v*(1-a) for i,v in enumerate(w)]
 for i,j in enumerate((0,1,2,5)):out[j]+=(1-w[4])*a*h[i]/total
 return tuple(out)
BLOCK="""// Art floor: replace broad pale non-rock substrate in physically dry
// wooded habitat with genuine dark leaves_forest_ground PBR. Source role
// heights compete locally; rock and open grass remain physically distinct.
// UV1.y is the native dry physical habitat proposal, zero on wet vertices.
float ArtFloorAmount=.96*saturate(StudioArtForestFloorActive)*smoothstep(.08,.52,saturate(StudioMappedFarSubstrate.y))*smoothstep(.18,.44,c)*(1.-smoothstep(.52,.78,r))*(1.-smoothstep(.66,.92,saturate(StudioMappedHabitat.y)))*(.85+.15*smoothstep(.24,.64,patch));
if(ArtFloorAmount>0.){
    float ArtDamp=smoothstep(.30,.78,m);
    float4 ArtPrior=float4(.10-.06*ArtDamp,.15-.04*ArtDamp,.70+.09*ArtDamp,.05+.01*ArtDamp);
    float4 ArtSourceHeight=float4(SoilP.b,MossLitterP.b,LeafP.b,GreenMossP.b);
    float4 ArtBlend=ArtPrior*(.70+.60*saturate(ArtSourceHeight));
    ArtBlend/=max(dot(ArtBlend,float4(1.,1.,1.,1.)),1e-6);
    float ArtNonRock=(1.-RockW)*ArtFloorAmount;
    float ArtRetain=1.-ArtFloorAmount;
    SoilW*=ArtRetain; MossLitterW*=ArtRetain; LeafW*=ArtRetain; NeedleW*=ArtRetain; GreenMossW*=ArtRetain; SpringCoverW*=ArtRetain; MeadowW*=ArtRetain;
    SoilW+=ArtNonRock*ArtBlend.x; MossLitterW+=ArtNonRock*ArtBlend.y; LeafW+=ArtNonRock*ArtBlend.z; GreenMossW+=ArtNonRock*ArtBlend.w;
}
"""
assert BASE.count('float3 base=')==1
HLSL=BASE.replace('float3 base=',BLOCK+'float3 base=',1)

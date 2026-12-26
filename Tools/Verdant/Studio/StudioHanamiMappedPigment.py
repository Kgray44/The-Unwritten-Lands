"""Mapped Rosewater pigment role reassignment; genuine existing seven source PBR maps.
No recoloring, displacement, habitat/population change or weather calibration.
"""
from StudioHanamiSpringFloorMaterial import HLSL as BASE
import math
def sat(v):return max(0.,min(1.,v))
def smooth(a,b,v):
 t=sat((v-a)/(b-a));return t*t*(3.-2.*t)
def weights(w,m,c,r,field,grass,patch,active):
 if len(w)!=7 or any(not math.isfinite(v) or not 0<=v<=1 for v in (*w,m,c,r,field,grass,patch,active)) or abs(sum(w)-1)>1e-7:raise ValueError("normalized existing weights and map")
 soil,litter,leaf,needle,rock,moss,spring=w
 region=smooth(.28,.75,field)*active
 broad=needle*region*.85;needle-=broad;leaf+=broad
 cover=region*smooth(.25,.65,grass)*smooth(.20,.55,m)*(1.-smooth(.50,.90,c))*(1.-smooth(.23,.64,r))*(.50+.50*smooth(.24,.58,patch))*.80
 a=soil*cover;b=litter*cover*.65;d=leaf*cover*.35
 return (soil-a,litter-b,leaf-d,needle,rock,moss,spring+a+b+d)
BLOCK="""// Existing mapped HanamiFloor and Grass are authored habitat, not measured plant coverage.
// Actual UV2 zeros wet/channel vertices; ordinary UV0 and existing PBR unaffected.
float HRegion=smoothstep(.28,.75,saturate(StudioMappedHabitat.x))*saturate(StudioMappedPigmentActive);
float HBroad=NeedleW*HRegion*.85;
NeedleW-=HBroad; LeafW+=HBroad;
float HCover=HRegion*smoothstep(.25,.65,saturate(StudioMappedHabitat.y))*smoothstep(.20,.55,m)*(1.-smoothstep(.50,.90,c))*(1.-smoothstep(.23,.64,r))*(.50+.50*smoothstep(.24,.58,patch))*.80;
float HSoil=SoilW*HCover, HLitter=MossLitterW*HCover*.65, HLeaf=LeafW*HCover*.35;
SoilW-=HSoil; MossLitterW-=HLitter; LeafW-=HLeaf; SpringCoverW+=HSoil+HLitter+HLeaf;
"""
needle="float2 SpringCoverUV="
assert BASE.count(needle)==1
HLSL=BASE.replace(needle,BLOCK+needle,1)

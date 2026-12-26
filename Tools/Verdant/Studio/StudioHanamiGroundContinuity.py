"""One source material; independent coat and far mapped role toggles.
Actual UE5.9 procedural main terrain UV1 far (formerly redundant metres),
UV3 coat; no coordinate packing or landscape/physics change.
"""
from StudioHanamiLitterCoat import HLSL as BASE,weights as coat
from StudioHanamiFarSubstrate import BLOCK,weights as far
def weights(w,region,grass,litter,canopy,rock,patch,moisture,far_meadow,far_forest,coat_active,far_active):
 return far(coat(w,region,grass,litter,canopy,rock,patch,moisture,coat_active),far_meadow,far_forest,moisture,patch,far_active)
assert BASE.count("float2 SpringCoverUV=")==1
HLSL=BASE.replace("float2 SpringCoverUV=",BLOCK+"float2 SpringCoverUV=",1)

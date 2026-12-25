"""Rock-only genuine tileable surface. Other source PBR and geometry unchanged."""
from StudioGroundMaterial import HLSL as BASELINE,PARAMS,LAYERS,TILE_METRES as BASE_TILES
TILE_METRES={**BASE_TILES,"Rock":3.0}
old="float2 RockUV=UV0*0.363636364;"
new="float2 RockUV=UV0*0.666666667;"
assert BASELINE.count(old)==1
HLSL=BASELINE.replace(old,new,1)

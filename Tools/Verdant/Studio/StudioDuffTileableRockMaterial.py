"""Exact existing DuffBeds graph with only the qualified 3m CC0 rock source."""
from StudioDuffBedsMaterial import HLSL as DUFF,PARAMS,LAYERS,TILE_METRES as DUFF_TILES
from StudioTileableRockMaterial import old,new
assert DUFF.count(old)==1
HLSL=DUFF.replace(old,new,1)
TILE_METRES={**DUFF_TILES,"Rock":3.0}
ROCK_BINDINGS={k:"/Game/Foundry/StudioTerrain/TileableRock/T_MossyRock"+k.removeprefix("Rock") for k in ("RockBase","RockNormal","RockORH")}

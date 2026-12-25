"""Separate actual surface film from habitat; exact Duff+3m rock PBR."""
from StudioDuffTileableRockMaterial import HLSL as BASE, PARAMS as OLD, LAYERS, TILE_METRES, ROCK_BINDINGS
import math
PARAMS={**OLD,"GroundWetness":0.}
OLD_WET="""float wet=m*(1.-.65*e)*saturate(StudioWetResponse);
float wetDiffuse=1.-.22*wet*(1.-.65*RockW);
SurfaceNormal=normalize(float3(normal.xy,max(.10,normal.z)));
SurfaceRough=clamp(rough-.16*wet*(1.-.50*RockW),.22,.98);
SurfaceAO=saturate(ao);
return saturate(base*wetDiffuse);"""
NEW_WET="""// Habitat moisture is a potential, not a measured surface film.
// Only the soil layer retains the old bounded habitat darkening prior.
// A real live surface film darkens the authentic materials once, not twice.
float habitatSoil=m*(1.-.65*e)*saturate(StudioWetResponse);
float film=saturate(GroundWetness)*saturate(StudioWetResponse);
float soilWet=max(habitatSoil,film);
float3 diffuse=SoilB*SoilW*(1.-.22*soilWet)+MossB*MossW*(1.-.22*film)+LeafB*LeafW*(1.-.22*film)+NeedleB*NeedleW*(1.-.22*film)+RockB*RockW*(1.-.077*film);
SurfaceNormal=normalize(float3(normal.xy,max(.10,normal.z)));
SurfaceRough=clamp(rough-.16*film*(1.-.50*RockW),.22,.98);
SurfaceAO=saturate(ao);
return saturate(diffuse);"""
assert BASE.count(OLD_WET)==1
HLSL=BASE.replace(OLD_WET,NEW_WET,1)
def response(m,e,film,weights,rough,response=1.):
    if len(weights)!=5 or not all(math.isfinite(v) and 0<=v<=1 for v in (m,e,film,rough,response,*weights)) or not math.isclose(sum(weights),1.,abs_tol=1.e-8):
        raise ValueError("Invalid physical optical inputs")
    f=film*response;soil=max(m*(1.-.65*e)*response,f)
    return (1.-.22*soil,1.-.22*f,1.-.22*f,1.-.22*f,1.-.077*f),max(.22,min(.98,rough-.16*f*(1.-.5*weights[4])))

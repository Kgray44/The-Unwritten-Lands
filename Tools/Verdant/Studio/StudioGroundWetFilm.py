"""Studio V1 derivative: ecological soil dampness is not a live surface film."""
import math
from StudioGroundMaterial import HLSL as V1, PARAMS as V1_PARAMS, LAYERS, TILE_METRES, sat, wetting
OLD="SurfaceRough=clamp(rough-.16*wet*(1.-.50*RockW),.22,.98);"
NEW="float film=saturate(GroundWetness);\nSurfaceRough=clamp(rough-.16*film*(1.-.50*RockW),.22,.98);"
assert V1.count(OLD)==1
HLSL=V1.replace(OLD,NEW)
PARAMS={**V1_PARAMS,"GroundWetness":0.}

def optical_response(moisture, exposure, rockweight, rough, film, response=1.):
    if not all(math.isfinite(x) for x in (moisture,exposure,rockweight,rough,film,response)):
        raise ValueError("nonfinite material input")
    diffuse,_=wetting(moisture,exposure,rockweight,response)
    return diffuse,max(.22,min(.98,rough-.16*sat(film)*(1.-.50*sat(rockweight))))

"""Windward shore foam variant. Author M_Surf once in a rendered UE editor."""
from Breeze import _travelling_wave
from CoastMaterials import _create
from Inlet import INLET
from Swell import bands, WAVES, NORMAL, OFFSET


# The ripple fields already follow the wind. Use their contours for thin
# connected filaments and their interiors for pockets of clear water.
SHORE = """
float reach = max(0.01, FoamReachM);
float d = depthM / reach;
float rise = dot(crest, float3(0.56, 0.29, 0.15));
float front = 0.65 + 0.28*rise + 0.22*(patches.x-0.5) + 0.085*(patches.y-0.5);
float edgeDist = abs(d-front);
float widthAA = min(0.20, fwidth(d));
float edge = 1.0 - smoothstep(0.025, 0.14 + widthAA, edgeDist);
float wash = 1.0 - smoothstep(0.02, front + 0.12, d);
float closeDetail = 1.0 - smoothstep(0.018, 0.13, max(fwidth(p.x), fwidth(p.y)));
float field = dot(patches, float3(0.27, 0.46, 0.27));
float filament = abs(field - 0.51 + 0.07*rise);
float lace = 1.0 - smoothstep(0.013, 0.053 + min(0.10, fwidth(field)), filament);
float islands = smoothstep(0.48, 0.72, field);
float froth = lerp(0.34, saturate(0.72*lace + 0.84*islands), closeDetail);
float breaker = edge*(0.19 + 0.72*froth + 0.18*patches.x);
float backwash = wash*(0.075 + 0.85*froth);
float shoreFoam = (breaker + backwash)*(0.84 + 0.31*force);
float offshoreFoam = 0.36*compression*smoothstep(0.38, 0.72, field)*force;
float foam = saturate(FoamStrength*(shoreFoam + offshoreFoam));

// A narrow sand-colored fringe gives way to clearer blue-green shallows.
// Keep vertical displacement and the surface normal basis from Tidal Swell.
float shallows = exp(-0.62*depthM);
float3 tint = Shallows.rgb*float3(0.91,1.12,1.16);
float3 sandLight = tint*float3(2.7,0.96,0.74);
float3 sea = lerp(DeepWater.rgb, lerp(tint, sandLight, wash*0.62), shallows);
sea *= 1.0 + 0.18*(patches.x-0.5) + 0.058*crest.y;
SurfaceNormal = normalize(float3(-slope * WaveRelief * (1.0-0.45*foam), 1.0));
SurfaceRough = saturate(WaterRoughness + 0.061*force + 0.035*shallows + 0.38*foam);
return saturate(lerp(sea, FoamTint.rgb, foam));
"""


def surf_inputs():
    """Return surface HLSL, editable native parameters and unchanged WPO code."""
    table = bands()
    detail = _travelling_wave(INLET, .35).replace("GustStrength", "GustGain")
    begin = detail.index("// Swell and reflected")
    ripples = detail.index("// Three rotated fields")
    end = detail.index("// The shallow band")
    code = detail[:begin] + table + WAVES + NORMAL + detail[ripples:end] + SHORE
    parameters = {
        "WindVelocity": (6., 2., 0.), "GustGain": 1., "TimeOffset": 0.,
        "SwellGain": 1., "Choppiness": .65,
        "Shallows": (.044, .194, .173), "DeepWater": (.005, .028, .056),
        "FoamTint": (.72, .83, .81), "FoamReachM": .67, "FoamStrength": .91,
        "WaterRoughness": .094, "WaveRelief": 1.,
    }
    return code, parameters, table + OFFSET


def create_surf():
    code, parameters, displacement = surf_inputs()
    return _create("M_Surf", code, parameters, ocean=True, displacement=displacement)

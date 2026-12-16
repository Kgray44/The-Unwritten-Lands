"""Optional W0 coastal water master. Run create_inlet() in a rendered UE editor.

The existing ocean and its instances are preserved. This is surface shading
only, with the same clock, wind and vertex encoding as the Windward ocean.
"""
from CoastMaterials import _create


INLET = """
float2 p = PositionCm.xy * 0.01;
float t = ClockSeconds + TimeOffset;
float depthM = 8.0 * saturate(VertexData.r);
float exposure = saturate(VertexData.g);
float speed = length(WindVelocity.xy);
float2 dir = speed > 0.001 ? WindVelocity.xy / max(speed, 0.001) : float2(1, 0);
float2 across = float2(-dir.y, dir.x);
float2 uv = float2(dot(p, dir), dot(p, across));
float gust = saturate(GustStrength);
float force = saturate(speed * exposure / 10.0) * (1.0 + 0.52 * gust);

// Swell and reflected waves travel independently of the local wind.
// Filter by the projected footprint of each direction at grazing angles.
float4 kx = float4(0.28, -0.16, 0.84, -1.45);
float4 ky = float4(0.25, 0.58, -0.53, -0.69);
float4 projection = p.x*kx + p.y*ky;
float4 keep = saturate(1.25 - 0.58*fwidth(projection));
float4 phase = projection - t*float4(1.92, 2.43, 3.12, 3.97);
float4 crest = sin(phase)*keep;
float4 gradient = cos(phase)*keep*float4(0.073, 0.042, 0.021, 0.012);
float2 slope = float2(dot(kx, gradient), dot(ky, gradient));
float2 drift = float2(crest.x + 0.52*crest.y, crest.w - 0.63*crest.z);

// Three rotated fields of elongated wind ripples. Interpolate cell values
// and their analytic derivatives together, reusing the values for foam.
float3 patches = 0.5;
float2 axis = float2(0.93, 0.367);
float frequency = 1.42;
float transport = 1.16;
float ripple = 0.118;
[unroll] for (int i = 0; i < 3; ++i)
{
    float2 side = float2(-axis.y, axis.x);
    float2 wet = uv + drift*(0.19 / frequency);
    float2 grid = float2(dot(wet, axis), 0.51*dot(wet, side))*frequency;
    grid.x -= t*transport*frequency;
    float2 pixel = fwidth(grid);
    float visible = 1.0-smoothstep(0.21, 0.88, max(pixel.x, pixel.y));
    float2 cell = floor(grid);
    float2 f = frac(grid);
    float2 w = f*f*(3.0-2.0*f);
    float4 x = cell.x+float4(0,1,0,1);
    float4 y = cell.y+float4(0,0,1,1);
    // Integer mixing keeps close detail stable at the distant shore.
    uint4 bits = asuint((int4)x)*0x8da6b343u ^ asuint((int4)y)*0xd8163841u;
    bits = (bits ^ (bits >> 16u))*0x7feb352du;
    bits ^= bits >> 15u;
    float4 h = float4(bits >> 8u) * (1.0/16777216.0);
    float2 rows = lerp(h.xz, h.yw, w.x);
    patches[i] = lerp(0.5, lerp(rows.x, rows.y, w.y), visible);
    float2 grad = 6.0*f*(1.0-f)*float2(lerp(h.y-h.x, h.w-h.z, w.y), rows.y-rows.x);
    float2 windSlope = axis*grad.x + side*(0.51*grad.y);
    slope += (dir*windSlope.x + across*windSlope.y)*visible*ripple*force;
    axis = float2(0.82*axis.x+0.572*axis.y, -0.572*axis.x+0.82*axis.y);
    frequency *= 3.17;
    transport *= 0.54;
    ripple *= 0.86;
}

// The shallow band follows the bathymetry. A moving crest and a sparse
// trailing wash leave clear patches between the breaking edges.
float reach = max(0.01, FoamReachM);
float front = 0.70 + 0.21*crest.x - 0.14*crest.z + 0.18*(patches.x - 0.5);
float d = depthM / reach;
float edge = 1.0 - smoothstep(0.04, 0.29, abs(d - front));
float wash = 1.0 - smoothstep(0.02, front, d);
float lace = smoothstep(0.38, 0.72, dot(patches, float3(0.39, 0.38, 0.23)));
float foam = saturate((edge*(0.14+0.77*lace) + wash*(0.32+0.58*lace)) *
                      FoamStrength*(0.84+0.31*force));
SurfaceNormal = normalize(float3(-slope * WaveRelief * (1.0-0.45*foam), 1.0));
SurfaceRough = saturate(WaterRoughness + 0.061*force + 0.38*foam);
float3 sea = lerp(DeepWater.rgb, Shallows.rgb, exp(-depthM*0.76));
sea *= 1.0 + 0.18*(patches.x-0.5) + 0.058*crest.y;
return saturate(lerp(sea, FoamTint.rgb, foam));
"""


def create_inlet():
    """Create or reuse /Game/UnwrittenLands/Environment/M_Inlet."""
    return _create("M_Inlet", INLET, {
        "WindVelocity": (5.0, 2.0, 0.0), "GustStrength": 0.0, "TimeOffset": 0.0,
        "Shallows": (0.044, 0.194, 0.173), "DeepWater": (0.005, 0.028, 0.056),
        "FoamTint": (0.72, 0.83, 0.81), "FoamReachM": 0.67, "FoamStrength": 0.91,
        "WaterRoughness": 0.094, "WaveRelief": 1.0,
    }, ocean=True)

"""Optional M_Meadow master for the Windward heightfield, UE 5.9 editor only."""
from CoastMaterials import _create


MEADOW = """
float3 p = PositionCm.xyz * 0.01;
float heightM = p.z - SeaLevelCm * 0.01;
float2 uv = p.xy + p.z * float2(0.27, -0.41);

// Use the same four noise scales for albedo, wetness and micro-relief.
// Rotate each octave and filter the smallest features before the horizon.
float4 field = 0;
float2 slope = 0;
float2 axis = float2(0.96, 0.28);
float frequency = 0.17;
[unroll] for (int i = 0; i < 4; ++i)
{
    float2 side = float2(-axis.y, axis.x);
    float2 q = float2(dot(uv, axis), dot(uv, side))*frequency;
    float2 pixel = fwidth(q);
    float visible = 1.0 - smoothstep(0.21, 0.85, max(pixel.x, pixel.y));
    int2 cell = (int2)floor(q);
    uint4 x = asuint(cell.x) + uint4(0,1,0,1);
    uint4 y = asuint(cell.y) + uint4(0,0,1,1);
    uint4 bits = (x*0x8da6b343u) ^ (y*0xd8163841u);
    bits = (bits ^ (bits >> 16u))*0x7feb352du;
    bits ^= bits >> 15u;
    float4 h = float4(bits >> 8u) * (1.0/16777216.0);
    float2 f = frac(q);
    float2 w = f*f*(3.0-2.0*f);
    float2 rows = lerp(h.xz, h.yw, w.x);
    field[i] = visible*(lerp(rows.x, rows.y, w.y) - 0.5);
    float2 grad = 6.0*f*(1.0-f)*float2(lerp(h.y-h.x, h.w-h.z, w.y), rows.y-rows.x);
    slope += visible*(axis*grad.x + side*grad.y)*(0.13 + 0.22*i);
    frequency *= 5.18;
    axis = float2(0.6*axis.x - 0.8*axis.y, 0.8*axis.x + 0.6*axis.y);
}

// Island.cpp supplies the moisture gradient and neutral rock. Preserve
// those colors on slopes and carry the grass palette between blade clumps.
float3 base = VertexData.rgb;
float grain = dot(field, float4(0.22, 0.39, 0.35, 0.26))*GrainContrast;
float patchiness = dot(field.xyz, float3(0.62, 0.47, 0.30))*GrainContrast;
float turf = smoothstep(1.30, 3.90, heightM + patchiness*1.45)
           * smoothstep(0.018, 0.066, base.g-base.b);
float cover = smoothstep(-0.33, 0.27, patchiness);
float3 moss = lerp(float3(0.91,0.76,0.69), float3(0.32,0.66,0.57), cover);
base *= lerp(float3(0.88,0.91,0.95), moss, turf);

// Soft compression limits the brightest sand without flattening the dark
// rock. A ragged damp fringe follows the same sea datum as the inlet.
base /= 1.0 + max(0.0, base.r-0.15)*1.75;
float damp = 1.0-smoothstep(0.15, 0.97, heightM + grain*0.64);
float speckle = smoothstep(0.26, 0.48, field.w)*saturate(GrainContrast);
SurfaceNormal = normalize(float3(-slope*GrainRelief*(0.78 + 0.56*turf), 1));
SurfaceRough = clamp(DryRoughness - 0.43*damp + 0.14*grain, 0.12, 1.0);
float shade = clamp(1.0 + grain - 0.23*speckle, 0.38, 1.52)*(1.0 - 0.48*damp);
return saturate(base * GroundTint.rgb * shade);
"""


def create_meadow():
    """Create or reuse the new master without altering M_Terrain or the map."""
    return _create("M_Meadow", MEADOW, {
        "GroundTint": (1.0, 1.0, 1.0), "SeaLevelCm": 0.0,
        "DryRoughness": 0.84, "GrainContrast": 1.0, "GrainRelief": 0.22,
    })

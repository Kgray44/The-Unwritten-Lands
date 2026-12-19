"""Optional Terra shelf and shoulder correction. Reuse the three F1 textures."""
from hashlib import sha256

if __package__:
    from .Surfaces import replace_once
else:
    from Surfaces import replace_once

ROCK = "615e0ce8591f7960d935a862828d8c6b0402f7ab68f59c2c03efc1467f0473e6"
BED = "07b016b16bbc7e740946c8233562ba02e60c78561507e7780976dbe18f237554"
PARAMS = {"TileCm": 128., "ReliefGain": .81, "BedDetail": .86}
SKIN = "/Game/UnwrittenLands/Landscape/M_LittoralBeds"
ROOT = "/Game/UnwrittenLands/Verdant/Aesthetica/"


def reviewed(body, expected):
    body = body.replace("\r", "")
    if sha256(body.encode()).hexdigest() != expected:
        raise ValueError("Review changed source before creating a derivative")
    return body


def shoulder(source):
    """Keep world scale. Suppress the projection that stretches across a lip.

    Smooth mesh normals can point up on a nearly vertical triangle. Reject
    collapsed charts with the *geometric* projected areas before normalizing.
    Reorient the cap texture and its gradient together. The cap and YZ face
    then run along a shared strike instead of turning across each other.
    """
    code = reviewed(source, ROCK)
    code = replace_once(code, "vaWeight *= vaWeight;", """
float3 vaFace = abs(cross(dpdx,dpdy));
vaFace *= rsqrt(max(dot(vaFace,vaFace),1.e-30));
float3 vaSupport = smoothstep(.11,.46,vaFace);
vaWeight = vaWeight*(.32+.68*vaWeight)*vaSupport;
// Retain a chart if the smoothed and geometric normals are nearly orthogonal.
vaWeight += .026*vaFace*vaFace;
""")
    code = replace_once(code, "vaUVW.xy + float2(.11,.64)", "float2(vaUVW.y,-vaUVW.x) + float2(.31,.64)")
    return replace_once(code, "float3(vaN.x,vaN.y,0.)", "float3(-vaN.y,vaN.x,0.)")


# Terra encodes iron, quartz, fractures and the warped bed positions in RGB.
# Wetness input carries Living Landscape's rain response. These dry
# upland faces are outside the LittoralBeds sea wash and salt zone.
LEDGE = """
float3 w = Point.xyz*.01;
float3 n = normalize(RidgeNormal.xyz);
float pitch = 100./max(1.,TileCm);
// One continuous section, X along strike, rising uphill toward -Y.
// Measured on the Windward T1 skin. No second implicit set of strata.
float3 rise = float3(0.,-.58,.815);
float2 section = float2(w.x,dot(w,rise));
float2 phase = float2(dot(section,float2(.81,.47)),dot(section,float2(-.39,1.37)));
float2 warp = float2(.121,.052)*sin(phase);
float2 uv = (section+warp)*pitch;
float3 stone = Texture2DSample(VaBaseMap,VaBaseMapSampler,uv).rgb;
float3 pack = Texture2DSample(VaORHMap,VaORHMapSampler,uv).rgb;
float3 normal = UnpackNormalMap(Texture2DSample(VaNormalMap,VaNormalMapSampler,uv)).xyz;
float footprint = max(length(ddx(w)),length(ddy(w)));
float visibility = 1.-smoothstep(.016,.094,footprint);
float crown = clamp((pack.b-.5)*2.4,-.39,.39);
float detail = saturate(BedDetail);
float cover = smoothstep(.08,.90,Edge+crown*Edge*(1.-Edge)*1.6*detail);
float3 mineral = saturate(Pigment.rgb);
float3 fleck = clamp(stone-float3(.134,.130,.12),-.11,.24);
// Retain the vertex-painted quartz and warm joint faces. Recover the
// average bare substrate at contacts without painting a ring of shadow.
float3 face = mineral + fleck*detail*(.47+2.1*mineral);
float3 edgeTone = lerp(float3(.121,.114,.101),mineral,.75) + fleck*.17;
float3 albedo = max(.018,lerp(edgeTone,face,cover));
float moisture = saturate(Wetness);
float retention = saturate(.83-.36*crown+.19*(1.-pack.r)+.065*n.z);
float film = moisture*lerp(.76,retention,cover);
float dry = lerp(.72,clamp(pack.g+.042*(1.-n.z),.41,.96),cover*detail);
ShelfRough = max(.24,dry-.34*film);
ShelfAO = lerp(1.,pack.r,cover*detail);
// Transform the sampled slopes through the derivative of the warped section.
float2 bend = cos(phase)*float2(.121,.052);
float2 slope = normal.xy + float2(.81,.47)*bend.x*normal.x
                         + float2(-.39,1.37)*bend.y*normal.y;
float3 tilt = (float3(slope.x,0.,0.)+rise*slope.y)/max(.54,normal.z);
tilt -= n*dot(n,tilt);
float gain = cover*visibility*(1.-.23*film)*clamp(ReliefGain,0.,2.);
ShelfNormal = normalize(n+tilt*gain);
return saturate(albedo*(1.-film*float3(.35,.32,.31)));
"""

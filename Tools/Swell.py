"""Create the Windward native material from the CPU reference coefficients.
Existing masters are never overwritten. Runtime does not require this script.
"""
from pathlib import Path
import re
from CoastMaterials import _create
from Breeze import _travelling_wave
from Inlet import INLET


def bands():
    header = Path(__file__).resolve().parents[1] / "Source/UnwrittenLands/CoastSwell.h"
    table = header.read_text().split("Swells[] = {", 1)[1].split("};", 1)[0]
    fields = [tuple(map(float, row.split(","))) for row in re.findall(r"{([^{}]+)}", table)]
    if len(fields) != 3 or any(len(row) != 4 for row in fields):
        raise ValueError("Review swell table")
    return "\n".join("float3 " + name + " = float3(" + ", ".join(str(v) for v in col) + ");"
                     for name, col in zip(("wx", "wy", "amp", "startPhase"), zip(*fields)))


WAVES = """
float3 k = sqrt(wx*wx + wy*wy);
float3 phi = wx*p.x + wy*p.y - sqrt(9.81*k)*t + startPhase;
float3 dx = wx/k;
float3 dy = wy/k;
float q = saturate(Choppiness);
float scale = clamp(SwellGain,0.0,2.0) * smoothstep(0.0,4.0,depthM) * saturate(VertexData.b);
float3 waveHeight = sin(phi)*amp*scale;
float3 c = cos(phi)*amp*scale;
"""

OFFSET = """
float2 p = PositionCm.xy*0.01;
float t = ClockSeconds + TimeOffset;
float depthM = 8.0*saturate(VertexData.r);
""" + WAVES + """
return 100.0*float3(q*dot(c,dx), q*dot(c,dy), waveHeight.x+waveHeight.y+waveHeight.z);
"""

NORMAL = """
float3 footprint = saturate(1.25 - 0.58*fwidth(phi));
waveHeight *= footprint;
c *= footprint;
float xx = 1.0 - q*dot(dx*waveHeight,wx);
float xy = -q*dot(dx*waveHeight,wy);
float yy = 1.0 - q*dot(dy*waveHeight,wy);
float zx = dot(c,wx);
float zy = dot(c,wy);
float det = xx*yy-xy*xy;
float2 slope = float2(yy*zx-xy*zy,xx*zy-xy*zx)/max(0.25,det);
float3 crest = sin(phi)*footprint;
float2 drift = float2(crest.x+.52*crest.y,crest.z-.63*crest.x);
float compression = 1.0-smoothstep(.82,.925,det);
"""


def create_swell():
    table = bands()
    detail = _travelling_wave(INLET, .35).replace("GustStrength", "GustGain")
    begin = detail.index("// Swell and reflected")
    end = detail.index("// Three rotated fields")
    code = detail[:begin] + table + WAVES + NORMAL + detail[end:]
    code = code.replace("SurfaceNormal =", """
foam = saturate(foam + .36*compression*lace*force);
SurfaceNormal =""")
    return _create("M_TidalSwell", code, {
        "WindVelocity": (6.,2.,0.), "GustGain": 1., "TimeOffset": 0.,
        "SwellGain": 1., "Choppiness": .65,
        "Shallows": (.044,.194,.173), "DeepWater": (.005,.028,.056),
        "FoamTint": (.72,.83,.81), "FoamReachM": .67, "FoamStrength": .91,
        "WaterRoughness": .094, "WaveRelief": 1.,
    }, ocean=True, displacement=table+OFFSET)

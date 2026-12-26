"""Source contract only: new material must duplicate exact qualified rootwind;
no package edits, native author, or renderer acceptance implied."""
import math
WIDTH=4096
MAX_ROWS=24
MAX_GENERATION=16000000
HLSL=r"""
// SeatAtlas is RGBA32F, point Load; no normalized UV/mips or rounded root IDs.
// Row and Generation must be actual per-instance custom data in VS, and
// vertex-interpolated without half precision for the pixel opacity gate.
if(!isfinite(RootOrdinalUV)||!isfinite(Row)||!isfinite(Generation)
   ||RootOrdinalUV<=0||RootOrdinalUV>=1||Row<0||Row>=24
   ||Generation<1||Generation>16000000||frac(Row)!=0||frac(Generation)!=0)
    return float2(0,0);
int ordinal=(int)floor(RootOrdinalUV*4096.0);
if(abs(RootOrdinalUV-(ordinal+0.5)/4096.0)>0.0000002)
    return float2(0,0);
float4 seat=SeatAtlas.Load(int3(ordinal,(int)Row,0));
if(seat.y!=1.0||seat.z!=(ordinal+1)||seat.w!=Generation||
   !isfinite(seat.x)||abs(seat.x)>35.0)
    return float2(0,0);
return float2(seat.x,1.0);
"""
def decode(uv,row,generation,pixel):
    if not all(map(math.isfinite,(uv,row,generation))) or not (0<uv<1 and 0<=row<24 and 1<=generation<=MAX_GENERATION) or row%1 or generation%1:return (0,0)
    i=math.floor(uv*WIDTH)
    if abs(uv-(i+.5)/WIDTH)>2e-7:return (0,0)
    h,valid,token,g=pixel
    return (h,1) if valid==1 and token==i+1 and g==generation and math.isfinite(h) and abs(h)<=35 else (0,0)
# Author must preserve all original graph connections, including owner time,
# actual wind, root anchor, true original base pigment/SSS/normal/roughness.
# WPO = original WPO + float3(0,0,decoded.x), opacity mask = original alpha *
# decoded.y. Actual native mesh UV2 ordinal and row generation must be verified.
# Nanite masked programmable raster, WPO bounds, previous-frame skinning/
# render-thread atlas retirement, and GPU vertex/opacity readback are REQUIRED
# before activation; merely inspecting shader source cannot establish support.

"""Dry Wildwood boulder contacts on the exact Gneiss control, no new baked map."""
if __package__:
    from .Surfaces import replace_once
    from . import Ridge
else:
    from Surfaces import replace_once
    import Ridge

PARAMS = {"SeatValid":0., "SeatMix":1.}

# A coarse signed height in cm reconstructed from two linear bytes. Hardware
# bilinear would bow the diagonal of the gameplay triangle. The three Load
# operations use no sampler state. The stored alpha excludes uncertain beds.
CONTACT = """
float vsBlend = 0., vsHumid = 0., vsFoot = 0.;
float vsAltitude = localM.z;
float3 vsP = (PositionCm.xyz-SeatOrigin.xyz)*.01;
float vsSite = step(.999,SeatValid)*saturate(SeatMix)*(1.-smoothstep(.084,.19,footprint));
[branch] if (vsSite>0. && all(abs(vsP.xy)<482.))
{
    float2 vsUV = vsP.xy*.25+128.;
    int2 vsIJ = int2(floor(vsUV));
    float2 vsF = frac(vsUV);
    int vsFar = vsF.x+vsF.y>1. ? 1 : 0;
    float4 vsA = SeatGrid.Load(int3(vsIJ+int2(vsFar,vsFar),0));
    float4 vsB = SeatGrid.Load(int3(vsIJ+int2(1,0),0));
    float4 vsC = SeatGrid.Load(int3(vsIJ+int2(0,1),0));
    float3 vsHeight = round(float3(vsA.r,vsB.r,vsC.r)*255.)
                    + 256.*round(float3(vsA.g,vsB.g,vsC.g)*255.)-32768.;
    float3 vsWeight = float3(abs(1.-vsF.x-vsF.y),min(vsF.x,1.-vsF.y),min(vsF.y,1.-vsF.x));
    float vsAbove = vsP.z-.01*dot(vsHeight,vsWeight);
    vsHumid = dot(float3(vsA.b,vsB.b,vsC.b),vsWeight);
    vsBlend = vsSite*smoothstep(.02,.98,dot(float3(vsA.a,vsB.a,vsC.a),vsWeight));
    // No shadow rings. Erode the substance in the dry upper margin and
    // retain it in broken little pockets at the foot of a tilted stone.
    vsAltitude = lerp(localM.z,.15+vsAbove,vsBlend);
    vsFoot = vsBlend*(1.-smoothstep(.012,.205,vsAbove+.089*field.y+.061*field.z));
}
"""

EDGE = """
// A dry open rock holds little soil. Organic staining follows the damp
// site field while the existing shared GroundWetness still supplies rain.
mud *= lerp(1.,.49+.51*vsHumid,vsBlend);
"""
MOSS = """
colony += vsFoot*(.18*vsHumid+.19*field.y);
"""


def derive(source):
    code = Ridge.reviewed(source,Ridge.ROCK)
    code = replace_once(code,"float mud = 1.-smoothstep(.13,.39,localM.z",
                        CONTACT+"float mud = 1.-smoothstep(.13,.39,vsAltitude")
    code = replace_once(code,"mud *= saturate(ContactDirt);","mud *= saturate(ContactDirt);"+EDGE)
    return replace_once(code,"float moss = saturate(LichenCover)",MOSS+"float moss = saturate(LichenCover)")

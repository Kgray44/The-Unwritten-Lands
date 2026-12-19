"""F4B. Preserve the F4 close section and replace repeating distant detail."""
if __package__:
    from . import Bedrock
    from .Ridge import reviewed
    from .Surfaces import replace_once
else:
    import Bedrock
    from Ridge import reviewed
    from Surfaces import replace_once

DIGEST = {"Bedrock": "a58d5967617f574af37a5d61ca3a7a5d3f3032f60cf3fca8db6107d38e50b62a",
          "Outcrop": "c0cd320aeea7b79db006a6dedbd8f77d1f9902aa065485485e1a93b2d1a4c9f3"}

# The short axis of a pixel in surface metres remains short at a grazing
# contact. A long-axis cut would bleach the foreground at V05-edge.
SCALE = """
    float vdX = dot(vcDx,vcDx), vdY = dot(vcDy,vcDy), vdXY = dot(vcDx,vcDy);
    float vdMajor2 = .5*(vdX+vdY+length(float2(vdX-vdY,2.*vdXY)));
    float3 vdArea = cross(vcDx,vcDy);
    float vdWidth = sqrt(dot(vdArea,vdArea)/max(1.e-14,vdMajor2));
    float vdWide = smoothstep(.0045,.021,vdWidth);
    float vdGrain = 1.-smoothstep(.0075,.041,vdWidth);
    float2 vdField = 0.;
    [branch] if (vdWide>0.)
    {
        // Broad oxidation and weathering pockets. Independent horizontal
        // axes, with the longer courses tilted in the direction of the beds.
        // The first field also perturbs the second. Neither uses a tile.
        float2 vdQ = float2(dot(p,float3(.031,-.022,.008)),(p.z-.118*p.y)*.087);
        [unroll] for (uint vdI=0;vdI<2;++vdI)
        {
            uint2 vdCell = asuint((int2)floor(vdQ));
            uint4 vdBits = ((vdCell.x+uint4(0,1,0,1))*0x8da6b343u)
                         ^ ((vdCell.y+uint4(0,0,1,1))*0xd8163841u) ^ (0x7a114b53u+vdI);
            vdBits = (vdBits^(vdBits>>16u))*0x7feb352du;
            vdBits ^= vdBits>>15u;
            float2 vdT = frac(vdQ);
            vdT = vdT*vdT*(3.-2.*vdT);
            float4 vdH = float4(vdBits>>8u)*(1./16777216.)-.5;
            float2 vdRow = lerp(vdH.xz,vdH.yw,vdT.x);
            vdField[vdI] = lerp(vdRow.x,vdRow.y,vdT.y);
            vdQ = float2(dot(p,float3(.089,.141,-.034)),dot(p,float3(-.057,.026,.238)))
                  +float2(.93,-.58)*vdField.x;
        }
        vdField.y *= 1.-smoothstep(.52,2.35,vdWidth);
        vdField.x *= 1.-smoothstep(1.6,5.1,vdWidth);
    }
    float vdOxide = saturate(.46+.94*vdField.x-.61*vdField.y);
    float3 vcColor=float3(.134,.130,.120), vcPack=float3(.93,.67,.5), vcTilt=0.;
    float vcIron=vdOxide,vcSplit=0.;
    [branch] if (vdGrain>0.)
    {
"""

FADE = """
        // Keep the original contact colour and normals. Attenuate only
        // the brightest quartz first, then the complete repeating signal.
        float vdVein = smoothstep(.21,.345,vcColor.r);
        vcColor = lerp(float3(.134,.130,.120),vcColor,vdGrain*(1.-.61*vdWide*vdVein));
        vcPack = lerp(float3(.93,.67,.5),vcPack,vdGrain);
        vcTilt *= vdGrain;
        vcSplit *= vdGrain;
        vcIron = lerp(vcIron,vdOxide,vdWide);
    }
    float vdValue = 1.+vdWide*(.37*vdField.x+.32*vdField.y);
"""


def section():
    # Reuse the complete F4 projections, their derivatives, wetting and
    # contact code. The V01 base and Terra's thin relief must stay paired.
    start, core = Bedrock.SECTION.split("    float vcPitch =")
    charts, finish = ("    float vcPitch =" + core).split("    float vcCrown =")
    charts = replace_once(charts, "float3 vcColor=0.,vcPack=0.,vcTilt=0.;", "vcColor=0.; vcPack=0.;")
    for key in ("vcSplit", "vcIron"):
        charts = replace_once(charts, "float "+key+" =", key+" =")
    finish = replace_once(finish, "max(.022,vcRockColor)", "max(.022,vcRockColor*vdValue)")
    return start + SCALE + charts + FADE + "    float vcCrown =" + finish


SECTION = section()


def derive(kind, source):
    return replace_once(reviewed(source, DIGEST[kind]), Bedrock.SECTION, SECTION)

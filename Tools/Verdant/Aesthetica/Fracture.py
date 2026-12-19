"""12.8 m broken shale and quartz detail, on top of Escarpment's two charts."""
if __package__:
    from . import Escarpment
    from .Surfaces import replace_once
    from .Ridge import reviewed
else:
    import Escarpment
    from Surfaces import replace_once
    from Ridge import reviewed

BASE = "51da4e11d7d8ecb2afd48b53798eab97d557e6a2f57147eefb7bf901f173b151"
PARAMS = {"JointMix": 1., "JointRelief": 1.12}

# Keep the original blend, wet film and all sand operations. Only extend
# the mineral signal where the original stone test is exactly one. Neither
# BankUV nor a new uniform water level is a proxy for the wet line.
FOOT = """
float vgMix = saturate(JointMix)*veRegion;
float vgToe = smoothstep(.04,.32,heightM)*(1.-smoothstep(1.38,3.4,heightM))
            *smoothstep(.08,.245,veSlope)*(1.-veApron)*saturate(CliffMix)
            *(1.-smoothstep(.0158,.017,VertexData.g-VertexData.b))
            *(1.-smoothstep(0.,.0025,max(BankUV.x,BankUV.y)));
float vgCoverage = vgMix*lerp(vgToe,1.,vcMask);
[branch] if (vcMask>0. || vgCoverage>0.)
"""

# Reuse the costly fold sincos. Change the size and phase relative to both
# other sections. The gradient and normal use the same analytic Jacobian.
DETAIL = """
            [branch] if (vgStrength>0.)
            {
                float3 vgU = u+1.42*rate.x*du+.43*rate.y*dv;
                float3 vgV = vfD+.92*rate.y*dv-.18*rate.x*du;
                float2 vgQ = q+float2(.54*fold.x+.43*fold.y,.40*fold.y-.18*fold.x);
                float2 vgX = float2(dot(vcDx,vgU),dot(vcDx,vgV))/12.8;
                float2 vgY = float2(dot(vcDy,vgU),dot(vcDy,vgV))/12.8;
                float4 vgField = VgField.SampleGrad(VgFieldSampler,vgQ/12.8+OFFSET,vgX,vgY);
                float2 vgN = vgField.rg*2.-1.;
                vgTilt += (vgU*vgN.x+vgV*vgN.y)*(w*rsqrt(max(.29,1.-dot(vgN,vgN))));
                vgMatter += w*vgField.ba;
            }
"""

INIT = """
    float vgStrength = vgCoverage*(1.-smoothstep(.135,.38,vdWidth));
    float2 vgMatter = 0.;
    float3 vgTilt = 0.;
"""

FINISH = """
    [branch] if (vgStrength>0.)
    {
        // Temper pale dry faces with mineral value, independent of sun
        // or camera direction. Preserve all existing wetness and tracks.
        float vgValue = clamp(.16+1.36*vgMatter.x,.31,1.31);
        base *= lerp(1.,vgValue,vgStrength);
        SurfaceAO *= lerp(1.,vgMatter.y,vgStrength);
        float vgDry = (1.-reservoir)*(1.-damp);
        rough += (.087*(.48-vgMatter.x)+.079*(.91-vgMatter.y))*vgStrength*vgDry;
        float2 vgLocal = float2(dot(vgTilt,Parameters.TangentToWorld[0].xyz),
                                dot(vgTilt,Parameters.TangentToWorld[1].xyz));
        slope -= 3.15*clamp(CliffRelief,0.,2.)*clamp(JointRelief,0.,1.6)*vgStrength*vgLocal;
    }
"""


def derive(source):
    code = reviewed(source,BASE)
    code = replace_once(code,"[branch] if (vcMask>0.)",FOOT)
    # Skip Gneiss and distant oxide on shore-only fragments. Map data
    # inside the original blend is never read for an absent material.
    code = replace_once(code,"if (vdGrain>0.)","if (vcMask>0. && vdGrain>0.)")
    code = replace_once(code,"if (vdWide>0.)","if (vcMask>0. && vdWide>0.)")
    wall = INIT+Escarpment.WALL
    for i,offset in enumerate(("float2(.13,.41)","float2(.72,.27)")):
        chart = Escarpment.chart(i)
        coarse = "            float2 x ="
        # Only the near field is needed in the exposed coastal strip.
        amended = replace_once(chart,coarse,DETAIL.replace("OFFSET",offset)+
                               "            [branch] if (vcMask>0.)\n            {\n"+coarse)
        amended = replace_once(amended,"vfMatter += (.58*small.ba+.42*large.ba)*w;",
                               "vfMatter += (.58*small.ba+.42*large.ba)*w;\n            }")
        wall = replace_once(wall,chart,amended)
    code = replace_once(code,Escarpment.WALL,wall)
    end = "SurfaceAO = lerp(SurfaceAO,vcPack.r*(1.-.11*vcSplit),vcMask);"
    return replace_once(code,end,end+FINISH)

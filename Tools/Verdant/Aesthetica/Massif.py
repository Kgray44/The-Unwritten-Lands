"""Original exposures on the existing dry Wildwood cliff lobe only."""
if __package__:
    from . import Escarpment, Ridge
    from .Surfaces import replace_once
else:
    import Escarpment, Ridge
    from Surfaces import replace_once

SWALE = "58ce71c63ee9f76eaf7d76938f926aa842eeceeb"
MULCH = "653a7eeff24045d778b0ff592d57fc97acf14281"
BASE = "48cc113ae7ba661ce52d0bf8cb1dd9124d69c64dda9c027a2e85c6a50f18a788"
PARAMS = {"MassifMix":1., "MassifRelief":1.}

# Leave the blend and water law intact. Use the same surface differential
# as the fine rock. Lose large structure last in a grazing view.
GATE = """
    float vxGain = saturate(MassifMix)*veRegion*vcDryLand
                 *smoothstep(.05,.40,vcMask)*smoothstep(.105,.235,veSlope)
                 *smoothstep(.12,.43,veSite.y)*(1.-smoothstep(0.,.01,vrBank))
                 *(1.-smoothstep(0.,.05,damp))
                 *(1.-smoothstep(.30,.95,vdWidth));
    [branch] if (vxGain>0.)
    {
        uint vxWidth,vxHeight;
        VxField.GetDimensions(vxWidth,vxHeight);
        vxGain *= smoothstep(32.,128.,float(min(vxWidth,vxHeight)));
    }
    float3 vxTilt = 0.;
    float2 vxMatter = 0.;"""


def chart(index):
    # Use the unnormalized site equations, in metres. Reuse the existing
    # sincos pairs. Differentiate the warped coordinates analytically for
    # both filtering and normal reconstruction, even at a chart boundary.
    axis = Escarpment.AXES[index]
    shift = (".17",".71")[index]
    return f"""
            float vxShare = smoothstep(.20,.80,w);
            [branch] if (vxGain>0. && vxShare>0.)
            {{
                float3 vxJ = float3{axis}, vxD = float3{Escarpment.DIP};
                float2 vxQ = float2(dot(p,vxJ)+1.16*fold.x+.44*fold.y,dot(p,vxD)+.35*fold.y);
                float3 vxU = vxJ+1.16*rate.x*du+.44*rate.y*dv;
                float3 vxV = vxD+.35*rate.y*dv;
                float2 vxX = float2(dot(vcDx,vxU),dot(vcDx,vxV))/48.;
                float2 vxY = float2(dot(vcDy,vxU),dot(vcDy,vxV))/48.;
                float4 vxRock = VxField.SampleGrad(VgFieldSampler,vxQ/48.+float2({shift},0.),vxX,vxY);
                float2 vxN = vxRock.rg*2.-1.;
                // Smoothly limit steep flanks. For chart slope t the
                // packed normal gives t/sqrt(1+t*t). The extra term below
                // yields t/sqrt(1+1.72*t*t) without a hard highlight cut.
                vxTilt += (vxU*vxN.x+vxV*vxN.y)*(vxShare*rsqrt(1.+.72*dot(vxN,vxN)));
                // Darker mineral stains follow broken joint flanks.
                // Both signs receive the same treatment in every light.
                float vxJoint = smoothstep(.11,.60,abs(vxN.x))*(1.-smoothstep(.18,.53,abs(vxN.y)));
                vxMatter += vxShare*float2(saturate(vxRock.b-.21*vxJoint),vxRock.a);
            }}"""


# vcRetention and vcWet have already been evaluated. Leave the underlying
# fine fracture, soil and tread terms in place. Tangent projection follows.
EXPOSURE = """[branch] if (vxGain>0.)
    {
        float vxBreak = saturate(2.2*(.96-vxMatter.y));
        float vxValue = clamp(.86+1.58*(vxMatter.x-.50),.36,1.32);
        float3 vxMineral = lerp(float3(.80,.92,1.04),float3(1.04,1.01,.97),
                                smoothstep(.24,.69,vxMatter.x));
        float3 vxBed = clamp(vcRockColor*vxValue*vxMineral,.019,.34);
        vcRockColor = lerp(vcRockColor,vxBed,vxGain);
        vcDry = clamp(vcDry+(.083*vxBreak+.091*(.50-vxMatter.x))*vxGain,.39,.96);
        vcPack.r *= lerp(1.,vxMatter.y,vxGain);
        veTilt += 1.55*vxGain*clamp(MassifRelief,0.,1.5)*clamp(SectionRelief,0.,1.5)*vxTilt;
    }
    """


def derive(source):
    code = Ridge.reviewed(source,BASE)
    start = "float3 veTilt = 0.;"
    code = replace_once(code,start,start+GATE)
    for index,phase in enumerate((".37,.21",".68,.87")):
        anchor = "float2 st = q*vfInv+float2("+phase+");"
        code = replace_once(code,anchor,anchor+chart(index))
    end = "float2 vcTangent = "
    return replace_once(code,end,EXPOSURE+end)

"""Preserve Litter and add a separately selectable walking-scale root mat."""
if __package__:
    from .Surfaces import replace_once
    from .Ridge import reviewed
else:
    from Surfaces import replace_once
    from Ridge import reviewed

BASE = "1ee908f1a04668d7aee4877fcec344c030bf15a08ac9549c0022c894d75df854"
PARAMS = {"SodMix":1., "SodRelief":1.}

# At grazing angles the short side can still resolve blades and chips.
# Limit the long side to <32 source texels, i.e. the exact atlas apron
# through mip 5. Retain the existing streamed-dimension check afterwards.
NEAR = """
float vsMix = saturate(SodMix);
// Singular lengths keep grazing coverage stable through rotations of
// the screen axes. Avoid subtracting two nearly equal eigenvalues.
float vsXX = dot(vlX,vlX), vsYY = dot(vlY,vlY);
float vsArea = abs(vlX.x*vlY.y-vlX.y*vlY.x);
float vsMajor = sqrt(.5*(vsXX+vsYY+length(float2(vsXX-vsYY,2.*dot(vlX,vlY)))));
float vsMinor = vsArea/max(.000001,vsMajor);
float vsVisible = (1.-smoothstep(.016,.0275,vsMajor))*(1.-smoothstep(.008,.017,vsMinor));
vlNear = lerp(vlNear,vsVisible,vsMix);
"""

# Resolve a continuous, less repetitive clod scale beneath the loose
# litter. Two different headings, unequal periods and a slowly bending
# metric chart. Both axes use the same Jacobian for filtering and tilt.
ROOTS = """
    float vsSpan = max(sqrt(vsArea),.40*vsMajor);
    float vsWeight = vsMix*vlLayer*(1.-smoothstep(.042,.123,vsSpan));
    [branch] if (vsWeight>0.)
    {
        float2 vsD0 = float2(.64,.53);
        float2 vsD1 = float2(-.49,.85);
        float2 vsT0 = float2(.35,-.46);
        float2 vsT1 = float2(.28,.19);
        float2 vsWave,vsRate;
        sincos(float2(dot(vlP,vsD0),dot(vlP,vsD1)),vsWave,vsRate);
        float2 vsP = vlP+vsT0*vsWave.x+vsT1*vsWave.y;
        float2 vsU = float2(1.,0.)+vsT0.x*vsRate.x*vsD0+vsT1.x*vsRate.y*vsD1;
        float2 vsV = float2(0.,1.)+vsT0.y*vsRate.x*vsD0+vsT1.y*vsRate.y*vsD1;
        float2 vsX = float2(dot(vsU,vlX),dot(vsV,vlX));
        float2 vsY = float2(dot(vsU,vlY),dot(vsV,vlY));
        float2x2 vsA = float2x2(.6,.8,-.8,.6)/6.4;
        float2x2 vsB = float2x2(12.,-5.,5.,12.)/(13.*5.54);
        float4 vsS = VsField.SampleGrad(VgFieldSampler,mul(vsA,vsP),mul(vsA,vsX),mul(vsA,vsY));
        float4 vsT = VsField.SampleGrad(VgFieldSampler,mul(vsB,vsP)+float2(.37,.58),
                                       mul(vsB,vsX),mul(vsB,vsY));
        float vsSplit = smoothstep(.12,.88,.5+.72*field.x-.56*field.y+.82*(vsT.a-vsS.a));
        float2 vsMatter = lerp(vsS.ba,vsT.ba,vsSplit)-.5;
        float vsStrength = vsWeight*(1.-.48*vlNear);
        float vsDry = 1.-vkDamp;
        float vsLump = clamp(1.+2.04*vsMatter.x+.30*vsMatter.y,.53,1.53);
        base *= 1.+vsStrength*(vsLump-1.);
        // Darker, damp clay in low gaps, with a weaker chromatic signal
        // under shed litter. Existing reservoir still owns wet response.
        float vsSoil = smoothstep(.016,.185,-vsMatter.y)*(.36+.31*vsDry);
        base = lerp(base,base*float3(1.04,.83,.72),vsStrength*vsSoil*(1.-vlDrop));
        rough += vsStrength*(.19*vsMatter.y-.13*vsMatter.x-.026*vsSoil);
        float2 vsN0 = vsS.xy*2.-1., vsN1 = vsT.xy*2.-1.;
        float2 vsG0 = mul(vsN0,vsA)*rsqrt(max(.25,1.-dot(vsN0,vsN0)));
        float2 vsG1 = mul(vsN1,vsB)*rsqrt(max(.25,1.-dot(vsN1,vsN1)));
        float2 vsN = 6.4*lerp(vsG0,vsG1,vsSplit);
        float2 vsTilt = vsN.x*vsU+vsN.y*vsV;
        float2 vsTangent = float2(dot(vsTilt,Parameters.TangentToWorld[0].xy),
                                  dot(vsTilt,Parameters.TangentToWorld[1].xy));
        slope -= 2.17*vsStrength*clamp(SodRelief,0.,1.5)*vsTangent;
    }
"""


def derive(source):
    code = reviewed(source,BASE)
    end = "float vlNear = 1.-smoothstep(.005,.016,vlWidth);"
    code = replace_once(code,end,end+NEAR)
    tail = "        vlBasin += vlReplace*1.5*vlPack.z;\n    }"
    return replace_once(code,tail,tail+ROOTS)

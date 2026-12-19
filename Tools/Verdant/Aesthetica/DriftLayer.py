"""At distance replace the visible regular kernels, preserving active wash."""
if __package__:
    from .Surfaces import replace_once
    from .Ridge import reviewed
else:
    from Surfaces import replace_once
    from Ridge import reviewed

BASE = "1ee908f1a04668d7aee4877fcec344c030bf15a08ac9549c0022c894d75df854"
PARAMS = {"DriftMix":1., "DriftRelief":1., "BankBlend":1.}

WARP = "(.97*field.y+1.44*field.z+.71*field.w)"
PATCH = """
// Compute the original bed outline before changing optical grain.
float vrOriginalBank = """+WARP+""";
// Use projected area for the transition. A shallow angle alone must not
// replace a resolvable walking surface. The chart never follows the camera.
float vrArea = abs(dxFloor.x*dyFloor.y-dxFloor.y*dyFloor.x);
float vrWidth = max(sqrt(vrArea),.16*sqrt(dot(dxFloor,dxFloor)+dot(dyFloor,dyFloor)));
float vrLine = max(1.18,.01*(clamp(RunupCm,0.,500.)+clamp(WetEdgeBlendCm,2.,150.)
                  +1.43*clamp(WetEdgeBreakupCm,0.,100.)));
float vrLand = smoothstep(vrLine,vrLine+.44,heightM)
               *saturate(CatchmentMix)*saturate(ValleyMix)*saturate(SurfaceMix)
               *smoothstep(0.,.88,strength)*step(.0001,dot(saturate(float4(RockUV,SoilUV)),float4(1.,1.,1.,1.)));
float vrWeight = saturate(DriftMix)*smoothstep(.045,.121,vrWidth)*vrLand;
[branch] if (vrWeight>0.)
{
    // A 153.6 m mineral field and a second, oblique 127.1 m reading.
    // Half-power combinations preserve local contrast without repeating
    // the pattern at either period. Both use existing wrap/filter state.
    float2x2 vrA = float2x2(.96,.28,-.28,.96);
    float2x2 vrB = float2x2(5.,-12.,12.,5.)/13.;
    float4 vrS = VrField.SampleGrad(VgFieldSampler,mul(vrA,uv)/153.6,
                    mul(vrA,dxFloor)/153.6,mul(vrA,dyFloor)/153.6)-.5;
    float4 vrT = VrField.SampleGrad(VgFieldSampler,mul(vrB,uv)/127.1+float2(.593,.351),
                    mul(vrB,dxFloor)/127.1,mul(vrB,dyFloor)/127.1)-.5;
    float2 vrBoth = vrS.rg*.72+vrT.rg*.69;
    // Retain the broad pigment that locates the original forest margins.
    float vrMass = clamp(dot(vrBoth,float2(.2268,.86)),-.5,.5);
    field.yzw = lerp(field.yzw,float3(vrMass,0.,0.),vrWeight);
    // Decode the signed derivatives of the same height in each chart.
    // Pull back through the actual projected metre axes to surface space.
    float2 vrD = .10*(.72*mul(vrS.ba,vrA)+(.69*153.6/127.1)*mul(vrT.ba,vrB));
    float3 vrSlope = float3(vrD,dot(vrD,float2(.14,-.19)));
    float2 vrTangent = float2(dot(vrSlope,Parameters.TangentToWorld[0].xyz),
                              dot(vrSlope,Parameters.TangentToWorld[1].xyz));
    slope = lerp(slope,vrTangent*clamp(DriftRelief,0.,2.),vrWeight);
    loamDelta *= 1.-vrWeight;
    bedTilt *= 1.-vrWeight;
}
"""


STOCK = "(1.-smoothstep(0.,.0025,max(BankUV.x,BankUV.y)))"
NOTE = "// Even the maximum bank warp at .0025 stays below the first .01 of gravel."
BANK = """// One dry transition for cliff, soil, litter and exposed stone. The
// original BankUV inputs and gravel, soak and film response are unchanged.
float vrBank = saturate(max(BankUV.x,BankUV.y));
float vrToe = vrBank+vrBank*max(0.,.615-vrBank)
             *clamp(.68*field.z+.34*field.y+.45*bedTilt.x,-.65,.65);
float vrMargin = (1.-smoothstep(.018,.615,vrToe))
               *(1.-smoothstep(.16,.70,gravel))*(1.-smoothstep(0.,.15,soak));
float vrDry = lerp((1.-smoothstep(0.,.0025,max(BankUV.x,BankUV.y))),vrMargin,
                   vrLand*saturate(BankBlend));"""


def derive(source):
    marker = "float strength = saturate(DetailStrength);"
    code = replace_once(reviewed(source,BASE),WARP,"vrOriginalBank")
    code = replace_once(code,marker,marker+PATCH)
    if code.count(STOCK)!=4:
        raise ValueError("Bank mask count")
    return replace_once(code.replace(STOCK,"vrDry"),NOTE,BANK)

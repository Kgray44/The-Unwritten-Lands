"""Dry inland quartzite for Windward, sharing projection and shading with Terra."""
if __package__:
    from .Ridge import reviewed
    from .Surfaces import FLOOR, replace_once
else:
    from Ridge import reviewed
    from Surfaces import FLOOR, replace_once

DUFF = "93e94d7ff570ec76c683e4702ee0dcb1002374645f37428eff3a635ee2e7f4dc"
PARAMS = {"CliffTileCm": 128., "CliffRelief": .87, "Bedding": .78}
# Orthonormal sections for the Windward V01 slope and the other quadrants.
# For N on the 53-degree cone, U=unit(cross((0,-.118,1),N)), V=cross(N,U).
# Sign changes occur only in the inactive projection. The second section
# enters smoothly far from the first one's central direction.
FRAMES = (
    (((.339158,-.934248,-.110241),(.603389,.126132,.787409)),
     ((-.486926,.867425,.102356),(-.491944,-.369191,.788473))),
    (((.888442,.455826,.053788),(-.315275,.520891,.793268)),
     ((-.920858,-.387213,-.045691),(.201865,-.573735,.793775))),
)

# The terrain material uses tangent normals. Keep its normal convention,
# artist strength and footprint code. UV1 is the original channel/depth mask.
MASK = """
float3 vcN = normalize(Parameters.TangentToWorld[2].xyz);
// Even the maximum bank warp at .0025 stays below the first .01 of gravel.
float vcDryLand = smoothstep(4.5,7.,heightM)*(1.-smoothstep(0.,.0025,max(BankUV.x,BankUV.y)));
float vcRock = smoothstep(.02,.88,stone)*smoothstep(.06,.20,1.-vcN.z)*vcDryLand;
float vcMask = vcRock*smoothstep(0.,.88,strength)*saturate(SurfaceMix)*saturate(CliffMix);
// Suppress residual duff reads and the final turf normal multiplier at
// full coverage, even with a trace of green in the packed ground colour.
turf *= 1.-vcMask;
"""

# The same section runs on the underlying ground and optional shallow skin.
# Take gradients before control diverges. No implicit LOD or derivatives
# inside the branches and no discontinuous per-face mapping.
START = """
float3 vcDx = ddx(p), vcDy = ddy(p);
[branch] if (vcMask>0.)
{
    float vcSpan = max(length(vcDx),length(vcDy));
    float vcFine = 1.-smoothstep(.019,.102,vcSpan);
    float vcPitch = 100./max(CliffTileCm,1.);
    float2 vcAspect = float2(dot(vcN.xy,float2(-.907735,-.419543)),
                             dot(vcN.xy,float2( .419543,-.907735)));
    float2 vcPower = vcAspect*vcAspect;
    float vcA = smoothstep(.20,.80,vcPower.x/max(1.e-5,vcPower.x+vcPower.y));
    // Metre-scale folding of the fine grain. Include its Jacobian in both
    // texture filtering and the direction of the mapped normal.
    float3 vcD1 = float3(.53,-.83,.45), vcD2 = float3(-.37,.21,1.17);
    float2 vcWave, vcRate;
    sincos(float2(dot(p,vcD1),dot(p,vcD2)),vcWave,vcRate);
    float2 vcBend = float2(.135,.049);
    float3 vcColor=0.,vcPack=0.,vcTilt=0.;
"""


def projection(index):
    (u, v), (other_u, other_v) = FRAMES[index]
    axis = "xy"[index]
    weight = "1.-vcA" if index else "vcA"
    return f"""
    [branch] if ({weight}>0.)
    {{
        float wgt = {weight};
        float3 u = vcAspect.{axis}>=0. ? float3{u} : float3{other_u};
        float3 v = vcAspect.{axis}>=0. ? float3{v} : float3{other_v};
        float2 coord = (float2(dot(p,u),dot(p,v))+vcBend*vcWave)*vcPitch;
        u += vcD1*(vcBend.x*vcRate.x);
        v += vcD2*(vcBend.y*vcRate.y);
        float2 gx=float2(dot(vcDx,u),dot(vcDx,v))*vcPitch;
        float2 gy=float2(dot(vcDy,u),dot(vcDy,v))*vcPitch;
        vcColor += wgt*VcBaseMap.SampleGrad(VcBaseMapSampler,coord,gx,gy).rgb;
        vcPack += wgt*VcORHMap.SampleGrad(VcORHMapSampler,coord,gx,gy).rgb;
        float3 tilt = UnpackNormalMap(VcNormalMap.SampleGrad(VcNormalMapSampler,coord,gx,gy)).xyz;
        vcTilt += (u*tilt.x+v*tilt.y)*(wgt/max(.53,tilt.z));
    }}
"""


END = """
    // Use Terra's dip, bed spacing and long joint family. Filter the
    // discontinuities away before they become subpixel lines.
    float vcDip = p.z-.118*p.y;
    float vcLayer = vcDip+.29*sin(1.16*vcDip)+.09*sin(2.6*vcDip);
    float vcCut = dot(p,float3(1.,.32,-.17))+.19*vcWave.x;
    float vcJoint = vcCut/3.74+.12*sin(.58*vcCut);
    float2 vcGap = abs(frac(float2(vcLayer,vcJoint)+.5)-.5);
    float2 vcWidth = float2(.079,.013);
    float2 vcPixel = vcSpan*float2(1.6,.40);
    float2 vcBreak = (1.-smoothstep(.12*vcWidth,vcWidth+.35*vcPixel,vcGap))
                    *(1.-smoothstep(.47*vcWidth,2.7*vcWidth,vcPixel));
    float vcIron = smoothstep(-.71,.85,.67*sin(vcLayer*1.36)+.44*vcWave.x+.21*vcWave.y);
    float vcJointOpen = vcBreak.y*smoothstep(-.47,.51,vcWave.y-.41*vcWave.x);
    float vcSplit = saturate(Bedding)*max(vcBreak.x*(.42+.49*vcIron),vcJointOpen);
    float vcCrown = clamp(2.5*(vcPack.b-.5),-.42,.42);
    float3 vcRockColor = lerp(float3(.123,.126,.122),float3(.174,.144,.110),vcIron);
    vcRockColor += (vcColor-float3(.134,.130,.120))*.84;
    vcRockColor = max(.022,vcRockColor)*(1.-.31*vcSplit);
    float vcRetention = saturate(.83-.34*vcCrown+.16*vcSplit+.15*(1.-vcPack.r));
    float vcWet = saturate(GroundWetness)*vcRetention;
    float vcDry = clamp(vcPack.g+.095*vcSplit-.04*vcCrown,.39,.96);
    float2 vcTangent = float2(dot(vcTilt,Parameters.TangentToWorld[0].xyz),
                              dot(vcTilt,Parameters.TangentToWorld[1].xyz));
    base = lerp(base,vcRockColor,vcMask);
    rough = lerp(rough,max(.23,vcDry-saturate(WetGloss)*vcWet),vcMask);
    shade = lerp(shade,1.-saturate(WetDarkening)*vcWet,vcMask);
    slope = lerp(slope,-3.15*clamp(CliffRelief,0.,2.)*vcTangent*vcFine,vcMask);
    relief = lerp(relief,1.-.23*vcWet,vcMask);
    SurfaceAO = lerp(SurfaceAO,vcPack.r*(1.-.11*vcSplit),vcMask);
}
"""

SECTION = START + projection(0) + projection(1) + END

# In the Terra skin the existing RGB provides a mineral shift only over
# raised, clear areas. Keep ground grain and the shared wet response through
# every edge, where stock shading used to give way to a flat painted border.
OUTCROP = """
float3 p=Point.xyz*.01;
float3 vcN=normalize(Parameters.TangentToWorld[2].xyz);
float vcMask=1.;
float GroundWetness=Wetness;
float3 base=0.;
float2 slope=0.;
float rough=.7,shade=1.,relief=1.;
SurfaceAO=1.;
""" + SECTION + """
// Modulate the dark grain proportionately. A constant iron correction
// clips the red channel in deep fissures, erasing fine mineral structure.
float3 vcNeutral = float3(.146,.135,.116);
float3 vcShift = clamp(Pigment.rgb-vcNeutral,-.076,.130);
base += vcShift*(.59*smoothstep(.05,.96,Edge))*saturate(base/vcNeutral);
SurfaceNormal = normalize(float3(-slope*GrainRelief*.78*relief,1));
SurfaceRough = clamp(rough,.12,1.);
return saturate(base*GroundTint.rgb*shade);
"""


def bedrock(source):
    """Derive only from reviewed F1. Keep the entire original boot pass last."""
    code = reviewed(source, DUFF)
    key = "float loose = strength*saturate(LooseCover);"
    code = replace_once(code, key, MASK + key.replace(";", "*(1.-vcMask);"))
    # On bare rock an unmodified F1 duff lookup has weight zero. Move only
    # these reads behind a branch with explicit matching gradients.
    begin, tail = FLOOR.split("float3 vaBase =")
    reads, body = tail.split("float vaHigh = vaPack.b-.5;")
    amount = "float vaAmount = saturate(SurfaceMix)*saturate(turf)*strength;"
    reads = replace_once(reads, amount, "")
    for ch in ("Base", "Normal", "ORH"):
        key = "Va"+ch+"Map"
        reads = replace_once(reads, "Texture2DSample("+key+","+key+"Sampler,vaUV)",
                             key+".SampleGrad("+key+"Sampler,vaUV,vaDx,vaDy)")
    guarded = begin + amount + """
float2 vaDx = ddx(vaUV), vaDy = ddy(vaUV);
float vaHigh = 0.;
SurfaceAO = 1.;
[branch] if (vaAmount>0.)
{
    float3 vaBase =""" + reads + "vaHigh = vaPack.b-.5;" + body + "}\n"
    code = replace_once(code, FLOOR, guarded)
    key = "float2 printDelta=PositionCm.xy-SoilArea.xy;"
    return replace_once(code, key, SECTION + key)

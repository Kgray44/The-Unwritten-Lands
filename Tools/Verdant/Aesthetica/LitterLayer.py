"""Wildwood only. Add one near-field layer to the verified Catchment body."""
if __package__:
    from .Surfaces import replace_once
    from .Ridge import reviewed
else:
    from Surfaces import replace_once
    from Ridge import reviewed

BASE = "86664858b13cf063aa9b16e002da0d32e00064da1134771eb8ba9887b232394f"
PARAMS = {"CanopyValid":0., "LitterMix":1., "LitterDepth":1.}
MAPS = ("VlCanopy","VlPigment","VlField")

# Height is in normalized +/-24 mm. All fields stay continuous across
# triangle edges. World derivatives precede both frac() and dynamic flow.
PREPARE = """
float2 vlP = (PositionCm.xy-VlOrigin.xy)*.01;
float2 vlX = ddx(vlP), vlY = ddy(vlP);
float vlWidth = max(length(vlX),length(vlY));
float vlLayer = step(.999,CanopyValid)*saturate(LitterMix)*vkEarth
              *(1.-smoothstep(.08,.24,veSlope));
float vlNear = 1.-smoothstep(.005,.016,vlWidth);
// With only the smallest mips resident the adjacent atlas page may
// bleed through an apron. Fall back to the existing material until ready.
[branch] if (vlNear*vlLayer>0.)
{
    uint vlPW,vlPH,vlFW,vlFH;
    VlPigment.GetDimensions(vlPW,vlPH);
    VlField.GetDimensions(vlFW,vlFH);
    vlNear *= smoothstep(64.,256.,float(min(min(vlPW,vlPH),min(vlFW,vlFH))));
}
float vlReplace = smoothstep(.14,.94,vlLayer)*vlNear;
vaAmount *= 1.-vlReplace;
"""

# Use one shared linear wrap sampler. The non-streamed canopy grid is
# explicitly clamped to texel centres. The atlas has a 32 px wrap apron on
# each side. Chart centres choose species only from frozen island data.
SURFACE = """
// The existing height is already attenuated by the part of the near
// layer it still owns. Add the complementary share exactly once.
float vlBasin = vaAmount*vaHigh;
[branch] if (vlLayer>0.)
{
    float2 vlGridUV = (clamp(vlP,-512.,512.)*.5+256.5)/513.;
    float4 vlSite = VlCanopy.SampleLevel(VgFieldSampler,vlGridUV,0.);
    float vlDrop = smoothstep(.018,.58,vlSite.x+vlSite.y);
    float vlUnder = saturate(.31*vkWoods+vlDrop-.28*vlSite.w);
    float vlDew = saturate(.26*vkDamp+.88*vlSite.z);
    float3 vlConifer = float3(.082,.048,.021);
    float3 vlAutumn = float3(.130,.074,.032);
    float3 vlDuff = lerp(vlConifer,vlAutumn,vlSite.y/max(.001,vlSite.x+vlSite.y));
    float3 vlFloor = lerp(vkTurf,vlDuff,vlUnder);
    vlFloor = lerp(vlFloor,float3(.051,.067,.025),.47*vlDew);
    vlFloor = lerp(vlFloor,vkSilt,vlSite.w);
    float vlTone = clamp(1.+.45*field.x-.33*field.y+.24*bedTilt.x,.66,1.42);
    base = lerp(base,vlFloor*vlTone,vlLayer*(.28+.59*vlDrop));

    [branch] if (vlNear>0.)
    {
        // A 62 cm triangular lattice. Each lattice point owns one rotated,
        // translated 84 cm patch. Shared vertices have identical transforms.
        float2 vlCell = float2(vlP.x-.577350269*vlP.y,1.154700538*vlP.y)/.62;
        float2 vlIJ = floor(vlCell), vlF = frac(vlCell);
        float vlFlip = step(1.,vlF.x+vlF.y);
        float3 vlBary = float3(abs(1.-vlF.x-vlF.y),abs(vlF.x-vlFlip),abs(vlF.y-vlFlip));
        // On the upper triangle the second point is (0,1), the third (1,0).
        float3 vlRGB = 0.;
        float4 vlPack = 0.;
        float2 vlTilt = 0.;
        [loop] for (int vlI=0;vlI<3;++vlI)
        {
            float vlWeight = max(0.,vlBary[vlI]-.028);
            [branch] if (vlWeight>0.)
            {
                float2 vlShift = vlI==0 ? float2(vlFlip,vlFlip) :
                    vlI==1 ? float2(1.-vlFlip,vlFlip) : float2(vlFlip,1.-vlFlip);
                float2 vlID = vlIJ+vlShift;
                float2 vlCentre = .62*float2(vlID.x+.5*vlID.y,.866025404*vlID.y);
                float2 vlCoord = (clamp(vlCentre,-512.,512.)*.5+256.5)/513.;
                float4 vlC = VlCanopy.SampleLevel(VgFieldSampler,vlCoord,0.);
                // Bounded integer domain, including the negative half of the island.
                uint2 vlKey = uint2(vlID+4096.);
                uint vlRand = vlKey.x*0x8da6b343u ^ vlKey.y*0xd8163841u;
                vlRand = (vlRand^(vlRand>>16))*0x7feb352du;
                vlRand = (vlRand^(vlRand>>15))*0x846ca68bu;
                vlRand ^= vlRand>>16;
                float vlPick = (float(vlRand&255u)+.5)/256.;
                float vlMass = saturate((vlC.r+vlC.g)*1.57)*(1.-.36*vlC.a);
                float vlSpruce = vlMass*vlC.r/max(.001,vlC.r+vlC.g);
                float vlPeat = vlMass+(1.-vlMass)*saturate(.76*vlC.b+.91*vlC.a);
                float2 vlPage = vlPick<vlSpruce ? float2(1.,0.) :
                    vlPick<vlMass ? float2(0.,1.) : vlPick<vlPeat ? float2(1.,1.) : float2(0.,0.);
                float vlAngle = float((vlRand>>8)&255u)/256.;
                float2 vlU = normalize(abs(frac(vlAngle+float2(0.,.25))*4.-2.)-1.);
                float2 vlV = float2(-vlU.y,vlU.x);
                float2 vlPhase = float2((vlRand>>16)&255u,vlRand>>24)/256.;
                float2 vlDelta = (vlP-vlCentre)/.84;
                float2 vlQ = frac(float2(dot(vlDelta,vlU),dot(vlDelta,vlV))+vlPhase);
                float2 vlUV = (.5*vlPage)+(32.+960.*vlQ)/2048.;
                float2 vlDX = float2(dot(vlX,vlU),dot(vlX,vlV))*(960./(.84*2048.));
                float2 vlDY = float2(dot(vlY,vlU),dot(vlY,vlV))*(960./(.84*2048.));
                float4 vlPig = VlPigment.SampleGrad(VgFieldSampler,vlUV,vlDX,vlDY);
                float4 vlData = VlField.SampleGrad(VgFieldSampler,vlUV,vlDX,vlDY);
                // Raised stones and intact leaves win a greater share than
                // their hollows. Include all channels in that same decision.
                float vlRise = vlPig.a-.5;
                float vlW = vlWeight*vlWeight*clamp(1.+6.4*vlRise,.31,2.4);
                float2 vlN = vlData.rg*2.-1.;
                float2 vlXY = (vlU*vlN.x+vlV*vlN.y)*rsqrt(max(.28,1.-dot(vlN,vlN)));
                float3 vlAlbedo = vlPig.rgb*vlPig.rgb;
                float vlHay = 1.-max(vlPage.x,vlPage.y);
                vlAlbedo *= lerp(float3(1.,1.,1.),float3(.43,.88,.68),vlHay*vkDamp);
                vlRGB += vlW*vlAlbedo;
                vlTilt += vlW*vlXY;
                vlPack += vlW*float4(vlData.ba,vlRise,1.);
            }
        }
        float vlInv = rcp(max(.0001,vlPack.w));
        vlPack.xyz *= vlInv;
        vlTilt *= vlInv;
        float2 vlNormal = float2(dot(vlTilt,Parameters.TangentToWorld[0].xy),
                                  dot(vlTilt,Parameters.TangentToWorld[1].xy));
        float vlAmount = vlNear*vlLayer;
        float vlEdge = saturate(vlAmount*(1.+(1.-vlAmount)*2.9*vlPack.z));
        base = lerp(base,vlRGB*(vlInv*vlTone),vlEdge);
        rough = lerp(rough,vlPack.x,vlEdge);
        SurfaceAO = lerp(SurfaceAO,vlPack.y,vlEdge);
        slope = lerp(slope,.23*slope-2.58*vlNormal*clamp(LitterDepth,0.,1.5),vlEdge);
        vlBasin += vlReplace*1.5*vlPack.z;
    }
}
"""


def derive(source):
    code = reviewed(source,BASE)
    code = replace_once(code,"float2 vaDx = ddx(vaUV)",PREPARE+"float2 vaDx = ddx(vaUV)")
    start = "float reservoir = saturate(GroundWetness);"
    code = replace_once(code,start,SURFACE+start)
    # Rain can collect in the new height depressions even with the
    # inherited Duff layer fully bypassed. The remaining wet law is intact.
    return replace_once(code,"vaAmount*1.52*vaHigh","1.52*vlBasin")

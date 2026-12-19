"""Dry sand and buried stones. The existing bed and active swash stay in charge."""
if __package__:
    from .Surfaces import replace_once
    from .Ridge import reviewed
else:
    from Surfaces import replace_once
    from Ridge import reviewed


BASE = "c1c01b0db7058428574a8cd18a248780c93645248ca8e2718d3df2b3f1ec042b"
PARAMS = {"BermMix":1., "BermRelief":1.}

PATCH = """
// A raised beach can stand well above the original 1.38 to 3.86 m
// shore transition. Fine and coarse accumulations move in opposite
// directions away from the neutral deposit value. Do not infer transport
// history, individual stone size, or the sea surface from that value.
float voLoose = smoothstep(.028,.244,abs(veSite.w-.5));
float voGrowth = max(vkH.x,vkH.y);
float voOpen = 1.-smoothstep(.06,.65,voGrowth);
float voFlat = (1.-smoothstep(.046,.166,veSlope))*(1.-smoothstep(.08,.37,veSite.y));
float voHigh = voLoose*voFlat*(.21+.79*voOpen)*(1.-smoothstep(4.63,6.4,heightM));
float voBed = max(sandMask,voHigh)*(1.-smoothstep(.36,.60,voGrowth))*(1.-vcMask)
            *saturate(BermMix)*vrLand*vrDry;
float voNear = 1.-smoothstep(.009,.052,max(vrWidth,.34*footprint));
float2 voX = ddx(p.xy), voY = ddy(p.xy);
[branch] if (voBed>0.)
{
    // Wash residual iron and weathered quartz into fine and coarse
    // patches using the same mineral fractions as the adjacent bluff.
    float voSort = smoothstep(.255,.773,veSite.w+.122*field.x-.091*field.y);
    float3 voFines = lerp(sand,SandMineralTint.rgb,.47);
    voFines *= lerp(float3(1.,1.,1.),veMineral,.41);
    float3 voStone = lerp(vkDust,float3(.129,.120,.104),.33);
    float3 voLand = lerp(voFines,voStone,.11+.57*voSort);
    float voShade = clamp(1.+.22*field.x+.11*field.y,.78,1.21);
    float voRough = .797-.096*voSort;
    float voAO = 1.;
    float2 voSlope = slope*.31;
    float voHeight = 0.;
    [branch] if (voNear>0.)
    {
        // Bend two metric charts together. Differentiate the same bend for
        // filtering and tangent slopes. At contacts prefer the higher crown.
        float2 voD0 = float2(.71,.54), voD1 = float2(-.89,.76);
        float2 voT0 = float2(.12,-.16), voT1 = float2(.103,.069);
        float2 voWave,voRate;
        sincos(float2(dot(p.xy,voD0),dot(p.xy,voD1)),voWave,voRate);
        float2 voP = p.xy+voT0*voWave.x+voT1*voWave.y;
        float2 voU = float2(1.,0.)+voT0.x*voRate.x*voD0+voT1.x*voRate.y*voD1;
        float2 voV = float2(0.,1.)+voT0.y*voRate.x*voD0+voT1.y*voRate.y*voD1;
        float2 voDx = float2(dot(voU,voX),dot(voV,voX));
        float2 voDy = float2(dot(voU,voY),dot(voV,voY));
        float2x2 voA = float2x2(.8,.6,-.6,.8);
        float2x2 voB = float2x2(8.,-15.,15.,8.)/17.;
        float4 voS = VoField.SampleGrad(VgFieldSampler,mul(voA,voP)/3.84,
                        mul(voA,voDx)/3.84,mul(voA,voDy)/3.84);
        float4 voT = VoField.SampleGrad(VgFieldSampler,mul(voB,voP)/4.37+float2(.43,.17),
                        mul(voB,voDx)/4.37,mul(voB,voDy)/4.37);
        float voPick = smoothstep(-.154,.154,.73*field.x-.78*field.y+.84*(voT.a-voS.a));
        float2 voMatter = lerp(voS.ba,voT.ba,voPick);
        // Reveal small shell fragments where fines leave a thin crust,
        // then chips and whole crowns. Height is relative to local sand.
        float voLip = lerp(.55,.024,voSort);
        float voEdge = .034+.14*(1.-voNear);
        float voCrown = smoothstep(max(0.,voLip-voEdge),voLip+voEdge,voMatter.y);
        float voShell = smoothstep(.68,.86,voMatter.x)*smoothstep(.009,.06,voMatter.y);
        float voShow = max(voCrown,voShell*.82);
        float3 voClast = lerp(float3(.042,.040,.037),float3(.244,.202,.144),
                             smoothstep(.16,.79,voMatter.x))*lerp(float3(1.,1.,1.),veMineral,.73);
        voClast = lerp(voClast,float3(.381,.309,.205),voShell);
        float voSandTone = clamp(1.+(voMatter.x-.51)*.79,.73,1.29);
        float3 voFresh = lerp(voFines*voSandTone,voClast,voShow);
        voLand = lerp(voLand,voFresh,voNear);
        voRough = lerp(voRough,clamp(.821-.167*voShow+.081*(.54-voMatter.x),.54,.91),voNear);
        float2 voN0 = 2.*voS.rg-1., voN1 = 2.*voT.rg-1.;
        float2 voG0 = mul(voN0,voA)*rsqrt(max(.25,1.-dot(voN0,voN0)));
        float2 voG1 = mul(voN1,voB)*rsqrt(max(.25,1.-dot(voN1,voN1)));
        float2 voN = lerp(voG0,voG1*(3.84/4.37),voPick);
        float2 voG = voN.x*voU+voN.y*voV;
        float2 voTilt = float2(dot(voG,Parameters.TangentToWorld[0].xy),
                               dot(voG,Parameters.TangentToWorld[1].xy));
        float voFace = .11+.89*voShow;
        voSlope -= 2.15*voNear*voFace*clamp(BermRelief,0.,1.6)*voTilt;
        float voRim = saturate(dot(voG,voG))*(1.-smoothstep(.08,.37,voMatter.y));
        voAO -= .28*voNear*voFace*voRim;
        voHeight = voNear*voShow*(voMatter.y-.136);
    }
    base = lerp(base,voLand,voBed);
    rough = lerp(rough,voRough,voBed);
    shade = lerp(shade,voShade,voBed);
    slope = lerp(slope,voSlope,voBed);
    SurfaceAO = lerp(SurfaceAO,voAO,voBed);
    vlBasin = lerp(vlBasin,.31*voHeight,voBed);
}
"""

PEBBLES = "float vbZone = saturate(PebbleMix)*strength*veRegion*veNear"
REDUCED = PEBBLES+"*(1.-smoothstep(.12,.89,voBed))"


def derive(source):
    marker = "float reservoir = saturate(GroundWetness);"
    code = replace_once(reviewed(source,BASE),marker,PATCH+marker)
    return replace_once(code,PEBBLES,REDUCED)

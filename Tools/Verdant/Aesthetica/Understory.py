"""Ground beneath woodland gaps. Keep species selection tied to actual parents."""
if __package__:
    from .Surfaces import replace_once
    from .Ridge import reviewed
else:
    from Surfaces import replace_once
    from Ridge import reviewed

BASE = "c1c01b0db7058428574a8cd18a248780c93645248ca8e2718d3df2b3f1ec042b"
PARAMS = {"HumusCover":1.}

UNDER = "    float vlUnder = saturate(.31*vkWoods+vlDrop-.28*vlSite.w);"
HABITAT = """
    // Humus is broken bark, fine soil, moss and short woody fragments.
    // The forest floor can retain it between crowns without inventing
    // spruce needles or deciduous litter where no parent contributes.
    // A fractional user value would force two pages across entire groves.
    // Switch the trial on or off. The habitat itself remains continuous.
    float vmGround = step(.5,HumusCover)*smoothstep(.35,.59,
                      vkH.x-.36*vkH.y+.15*vlSite.z-.26*vlSite.w);
    float vlUnder = saturate(.31*vkWoods+vlDrop-.28*vlSite.w+.44*vmGround*(1.-vlDrop));"""

READS = """                float4 vlPig = VlPigment.SampleGrad(VgFieldSampler,vlUV,vlDX,vlDY);
                float4 vlData = VlField.SampleGrad(VgFieldSampler,vlUV,vlDX,vlDY);"""
HAY = "                float vlHay = 1.-max(vlPage.x,vlPage.y);"

PATCH = HAY+"""
                float vmBlend = vmGround*vlHay;
                // Page 00 is thatch, page 11 is humus. Reuse both gradients
                // and the 32 px apron. Never slide UVs through another page.
                float2 vmUV = vlUV+.5*step(1.,vmBlend);
                float4 vlPig = VlPigment.SampleGrad(VgFieldSampler,vmUV,vlDX,vlDY);
                float4 vlData = VlField.SampleGrad(VgFieldSampler,vmUV,vlDX,vlDY);
                vlHay *= 1.-step(1.,vmBlend);
                float3 vlAlbedo = vlPig.rgb*vlPig.rgb;
                vlAlbedo *= lerp(float3(1.,1.,1.),float3(.43,.88,.68),vlHay*vkDamp);
                [branch] if (vmBlend>0. && vmBlend<1.)
                {
                    // Only thatch at forest margins can need a second pair.
                    // Blend linear pigment, packed normal, roughness, AO and
                    // height using one common height-biased coverage.
                    float4 vmPig = VlPigment.SampleGrad(VgFieldSampler,vlUV+.5,vlDX,vlDY);
                    float4 vmData = VlField.SampleGrad(VgFieldSampler,vlUV+.5,vlDX,vlDY);
                    float vmWeight = saturate(vmBlend+vmBlend*(1.-vmBlend)*2.4*(vmPig.a-vlPig.a));
                    vlAlbedo = lerp(vlAlbedo,vmPig.rgb*vmPig.rgb,vmWeight);
                    vlPig.a = lerp(vlPig.a,vmPig.a,vmWeight);
                    vlData = lerp(vlData,vmData,vmWeight);
                }"""
COLOUR = """                float3 vlAlbedo = vlPig.rgb*vlPig.rgb;
"""+HAY+"""
                vlAlbedo *= lerp(float3(1.,1.,1.),float3(.43,.88,.68),vlHay*vkDamp);
"""


def derive(source):
    code = replace_once(reviewed(source,BASE),UNDER,HABITAT)
    code = replace_once(code,COLOUR,"")
    return replace_once(code,READS,PATCH)

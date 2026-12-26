"""Source-only insertion for the already-qualified dark forest floor graph.
Native author must bind exact derivative PBR/mask textures separately. Default
zero preserves current terrain shader, substrate, rock, wet response and AO.
"""
BLOCK="""// Actual seated-petal deposition field in signed world metres.
// World mask samples are minted ONLY from verified native carpet seats.
if(StudioPetalDepositActive>0.){
float2 PetalWorldMaskUV=(metres+float2(256.,256.))/512.;
float PetalMap=saturate(StudioPetalDepositMask.SampleGrad(StudioPetalDepositMaskSampler,PetalWorldMaskUV,ddx(PetalWorldMaskUV),ddy(PetalWorldMaskUV)).r);
float2 PetalRepeatUV=metres/.28;
float4 PetalDepositB=StudioPetalDepositColorAlpha.SampleGrad(StudioPetalDepositColorAlphaSampler,PetalRepeatUV,ddx(PetalRepeatUV),ddy(PetalRepeatUV));
float3 PetalDepositN=UnpackNormalMap(StudioPetalDepositNormal.SampleGrad(StudioPetalDepositNormalSampler,PetalRepeatUV,ddx(PetalRepeatUV),ddy(PetalRepeatUV))).xyz;
float PetalDepositR=StudioPetalDepositRoughness.SampleGrad(StudioPetalDepositRoughnessSampler,PetalRepeatUV,ddx(PetalRepeatUV),ddy(PetalRepeatUV)).r;
// Existing mapped habitat input is independently zero on physical wet vertices.
// The mask producer also verifies original dry/support and cover boundaries.
float PetalTransfer=saturate(StudioPetalDepositActive)*min(PetalMap,.78)*saturate(PetalDepositB.a)*smoothstep(.25,.40,saturate(StudioMappedHabitat.x));
if(PetalTransfer>0.){
    // Preserve the exact existing rock contribution, not just a reduced weight.
    float NonRock=1.-RockW;
    base=RockB*RockW+(base-RockB*RockW)*(1.-PetalTransfer)+PetalDepositB.rgb*NonRock*PetalTransfer;
    normal=RockN*RockW+(normal-RockN*RockW)*(1.-PetalTransfer)+PetalDepositN*NonRock*PetalTransfer;
    rough=RockP.g*RockW+(rough-RockP.g*RockW)*(1.-PetalTransfer)+PetalDepositR*NonRock*PetalTransfer;
}
}
// Existing shared wet response, normal normalization and actual AO remain unchanged.
"""
def apply(base):
    lines=base.splitlines()
    indices=[i for i,line in enumerate(lines) if line.startswith("float ao=")]
    assert len(indices)==1 and all(base.count(x)==1 for x in ("float3 base=","float3 normal=","float rough="))
    i=indices[0];lines.insert(i+1,BLOCK)
    return "\n".join(lines)+"\n"
TEXTURE_INPUTS=("StudioPetalDepositMask","StudioPetalDepositColorAlpha","StudioPetalDepositNormal","StudioPetalDepositRoughness")
ACTIVE_INPUT="StudioPetalDepositActive"

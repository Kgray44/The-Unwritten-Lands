"""Derive a comparison-only soil treatment from the exact existing Mulch graph.
Actual scan dominates dry soil. The inherited stream/shore/shingle, physical
wetness, roughness and contact calculations stay in the copied graph unchanged.
No material editor dependency needed for source tests.
"""
from hashlib import sha256
import re
SOURCE_MASTER='/Game/UnwrittenLands/Verdant/Aesthetica/Mulch/M_Mulch'
SOURCE_INSTANCE='/Game/UnwrittenLands/Verdant/Aesthetica/Mulch/MI_Mulch'
SOURCE_HASHES={SOURCE_MASTER:'2521440cff9d67da629a5425cad1ed1f23ad2539bdafd5960b0c472485122dba',SOURCE_INSTANCE:'8f56bf8896abc38b839464dfcd0a9bc914ccc4da5dbc3dc0e221874084ff2083'}
ROOT='/Game/Foundry/RuntimeTerrain'
MASTER=ROOT+'/M_LanternWildwoodGround'
INSTANCE=ROOT+'/MI_LanternWildwoodGround'
ANCHOR='base = lerp(base,vaFloor,vaAmount);'
PATCH='''// Lantern comparison: scanned dry forest substrate, not procedural moss paint.
float vlDryMask = saturate(LanternGroundMix)*strength
    *(1.-smoothstep(.25,.85,saturate(stone)))
    *(1.-smoothstep(.20,.80,saturate(gravel)))
    *(1.-smoothstep(.10,.65,saturate(sandMask)))
    *(1.-smoothstep(.0025,.025,max(BankUV.x,BankUV.y)));
// Preserve the original scattered, wetness and geological channels. Only
// artwork of dry terrain changes. Original roughness and normals use actual scan.
vaFloor = lerp(vaFloor,vaBase,saturate(vlDryMask));
vaCover *= 1.-saturate(vlDryMask);
vaAmount = max(vaAmount,saturate(vlDryMask));
'''

def derive_v1(code):
    code=code.replace('\r','')
    if code.count(ANCHOR)!=1 or 'LanternGroundMix' in code:raise ValueError('Unexpected exact Mulch shader anchor')
    before=code.split(ANCHOR)[0]
    # The native source must expose these original semantic channels before
    # the insertion. Never assume unrelated graph variables exist.
    for name in ('stone','gravel','sandMask','BankUV','strength','vaFloor','vaCover','vaAmount','vaBase'):
        if not re.search(r'\b'+name+r'\b',before):raise ValueError('Missing reviewed Mulch channel '+name)
    if 'GroundWetness' not in code or 'vbZone' not in code:raise ValueError('Missing inherited wetness or shingle')
    return code.replace(ANCHOR,PATCH+ANCHOR)

# Exact source shader extracted from the pinned material package and matched
# against the native editor's code hash. Existing later Mulch overlays can
# paint over the earlier F1 sample, so do the authentic dry-soil composition
# immediately before the inherited reservoir/wetness and print calculations.
SOURCE_CODE_SHA="48cc113ae7ba661ce52d0bf8cb1dd9124d69c64dda9c027a2e85c6a50f18a788"
RUNTIME_CODE_SHA="783384001735bfad6e2a31b32ac603188d505f8f7fb4c879d86bf9ed29331e08"
RELIEF_CM=2.8
PARALLAX_STEPS=6
CACHE_ANCHOR="float vaHigh = 0.;"
CACHE_SAMPLE="float3 vaN = UnpackNormalMap(VaNormalMap.SampleGrad(VaNormalMapSampler,vaUV,vaDx,vaDy)).xyz;"
RESERVOIR="float reservoir = saturate(GroundWetness);"
CACHE_DECL="float3 lhCachedBase=0.,lhCachedPack=0.,lhCachedNormal=float3(0.,0.,1.); float lhCached=0.;\n"
CACHE_READ="\nlhCachedBase=vaBase; lhCachedPack=vaPack; lhCachedNormal=vaN; lhCached=1.;\n"
MICRO_PATCH="""// Comparison-only native scan soil; no changes to the canonical heightfield.
float lhDry = saturate(LanternGroundMix)*strength*inland
    *max(turf,vkEarth)*(1.-smoothstep(.25,.85,saturate(stone)))
    *(1.-smoothstep(.20,.80,saturate(gravel)))
    *(1.-smoothstep(.10,.65,saturate(sandMask)))
    *(1.-saturate(vcMask))*(1.-saturate(veApron))
    *(1.-smoothstep(.0025,.025,max(BankUV.x,BankUV.y)));
[branch] if (lhDry>0.)
{
    float3 lhEye = LanternCameraCm.xyz-PositionCm.xyz;
    float lhCamCm = length(lhEye);
    float3 lhView = lhEye/max(1.,lhCamCm);
    // Fade true source-height parallax by physical distance, projected pixel
    // footprint and glancing angle. No world displacement or invented noise.
    float lhNear = (1.-smoothstep(350.,1200.,lhCamCm))
                  *(1.-smoothstep(.015,.045,footprint))
                  *smoothstep(.20,.45,abs(lhView.z));
    float2 lhUV = vaUV;
    float3 lhBase=lhCachedBase,lhPack=lhCachedPack,lhN=lhCachedNormal;
    [branch] if (lhNear>.001 || lhCached<.5)
    {
        [branch] if (lhNear>.001)
        {
            // Six bounded ray steps after the initial read; actual source height is
            // ORH blue, and the original mip gradients stay camera-stable.
            float2 lhRay = float2(dot(lhView.xy,vaAxis),dot(lhView.xy,vaCross))
                /max(.25,abs(lhView.z))*clamp(LanternReliefCm,0.,3.)
                /max(1.,TileCm)*lhNear;
            float2 lhStep = lhRay/6.;
            float lhDepth=0.,lhSurface=1.-VaORHMap.SampleGrad(VaORHMapSampler,lhUV,vaDx,vaDy).b;
            float2 lhPrevUV=lhUV; float lhPrevGap=lhSurface;
            [loop] for (int lhI=0;lhI<6;++lhI)
            {
                if (lhDepth>=lhSurface) break;
                lhPrevUV=lhUV; lhPrevGap=max(0.,lhSurface-lhDepth);
                lhUV-=lhStep; lhDepth+=1./6.;
                lhSurface=1.-VaORHMap.SampleGrad(VaORHMapSampler,lhUV,vaDx,vaDy).b;
            }
            // Linear crossing refinement avoids abrupt quantized depth steps.
            float lhAfter=max(0.,lhDepth-lhSurface);
            float lhInter=lhPrevGap/max(.0001,lhPrevGap+lhAfter);
            lhUV=lerp(lhPrevUV,lhUV,saturate(lhInter));
        }
        lhBase=VaBaseMap.SampleGrad(VaBaseMapSampler,lhUV,vaDx,vaDy).rgb;
        lhPack=VaORHMap.SampleGrad(VaORHMapSampler,lhUV,vaDx,vaDy).rgb;
        lhN=UnpackNormalMap(VaNormalMap.SampleGrad(VaNormalMapSampler,lhUV,vaDx,vaDy)).xyz;
    }
    // Let the actual source soil, pebble and leaf pigment survive the later
    // legacy moss paint. Preserve downstream wetting, shoreline and prints.
    base=lerp(base,lhBase,lhDry);
    rough=lerp(rough,clamp(lhPack.g,.24,.96),lhDry);
    SurfaceAO=lerp(SurfaceAO,lhPack.r,lhDry);
    float2 lhTilt=(vaAxis*lhN.x+vaCross*lhN.y)/max(.52,lhN.z);
    float lhFine=1.-smoothstep(.021,.104,footprint);
    slope=lerp(slope,.25*slope-3.7*lhTilt*clamp(ReliefGain,0.,2.),lhDry*lhFine);
}
"""

def derive(code):
    code=code.replace('\r','')
    if 'LanternGroundMix' in code:raise ValueError('Private patch must start from exact stock shader')
    anchors=(CACHE_ANCHOR,CACHE_SAMPLE,RESERVOIR)
    if any(code.count(a)!=1 for a in anchors):raise ValueError('Unexpected exact Mulch micro-relief anchors')
    before=code.split(RESERVOIR)[0]
    for name in ('stone','gravel','sandMask','BankUV','strength','inland','turf','vkEarth','vcMask','veApron','vaUV','vaAxis','vaCross','vaDx','vaDy','footprint','base','rough','slope','SurfaceAO'):
        if not re.search(r'\b'+name+r'\b',before):raise ValueError('Missing reviewed Mulch channel '+name)
    if 'vbZone' not in code or 'SoilPrintCount' not in code:raise ValueError('Missing inherited shingle or footprint channels')
    return code.replace(CACHE_ANCHOR,CACHE_DECL+CACHE_ANCHOR).replace(CACHE_SAMPLE,CACHE_SAMPLE+CACHE_READ).replace(RESERVOIR,MICRO_PATCH+RESERVOIR)

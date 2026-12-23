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

def derive(code):
    code=code.replace('\r','')
    if code.count(ANCHOR)!=1 or 'LanternGroundMix' in code:raise ValueError('Unexpected exact Mulch shader anchor')
    before=code.split(ANCHOR)[0]
    # The native source must expose these original semantic channels before
    # the insertion. Never assume unrelated graph variables exist.
    for name in ('stone','gravel','sandMask','BankUV','strength','vaFloor','vaCover','vaAmount','vaBase'):
        if not re.search(r'\b'+name+r'\b',before):raise ValueError('Missing reviewed Mulch channel '+name)
    if 'GroundWetness' not in code or 'vbZone' not in code:raise ValueError('Missing inherited wetness or shingle')
    return code.replace(ANCHOR,PATCH+ANCHOR)

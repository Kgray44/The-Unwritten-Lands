"""Separate dry mixed-sediment study from the exact Mulch control."""
if __package__:
    from . import Massif, Ridge
    from .Surfaces import replace_once
else:
    import Massif, Ridge
    from Surfaces import replace_once

PARAMS = {"ColluviumMix":1.}
# The signed balance is already packed into UV3. Recover each rock fraction
# at the vertex. A fine-rich corner next to a talus-rich one must not invent
# a bare, stable patch in the middle of the triangle.
VERTEX = """float vuD = saturate(DepositUV.y);
return float2(1.-smoothstep(.14,.48,vuD),smoothstep(.52,.86,vuD));"""

ANCHOR = "float3 vkSoil = lerp(vkGrit,lerp(vkTurf,vkDuff,vkPeat),vkMat);"
RECOVER = """// Restore only lost mineral on actual mixed corners. Preserve
// resolved litter, banks, cliff blend, tread, water and placement masks.
float2 vuLoad = saturate(VuCover);
float vuGap = dot(vuLoad,float2(.61,1.))-max(.61*veFines,veTalus);
float vuOverlap = smoothstep(.02,.13,min(vuLoad.x,vuLoad.y));
float vuLoose = .91*saturate(ColluviumMix)*vuOverlap*smoothstep(.05,.65,vuGap);
// Fade before Mulch stops reading vlSite. Otherwise the transition to
// zero vlDrop could reveal a mineral line at the canopy slope cutoff.
vuLoose *= vcDryLand*(1.-smoothstep(0.,.01,vrBank))
          *(1.-smoothstep(.08,.24,veSlope))*(1.-vlDrop);
vkMat *= 1.-vuLoose;
"""


def derive(source):
    return replace_once(Ridge.reviewed(source,Massif.BASE),ANCHOR,RECOVER+ANCHOR)

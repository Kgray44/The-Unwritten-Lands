"""One woodland parent. Keep the reviewed Swale field and its exact slope scale."""
if __package__:
    from . import Understory as Wood
    from .Ridge import reviewed
    from .Surfaces import replace_once
else:
    import Understory as Wood
    from Ridge import reviewed
    from Surfaces import replace_once

BASE = "918a790dd04c34e6fd35d831fe1205ce5b08822719d8da521fdae3fbc841ad6d"
PARAMS = {**Wood.PARAMS,"LitterRetention":1.}
# The near pages use the longer screen axis (vlWidth). Taper their tint
# over the same width range as the distant relief, including grazing views.
# Keep habitat selection independent of view and relief strength.
TINT = ".44*vmGround*(1.-vlDrop)"
FADE = TINT+"*(1.-smoothstep(.045,.121,vlWidth))"

# Sample the same accepted-parent field once. The lower shore colour and
# the wash apron previously vetoed all litter even over sheltered fines.
# Keep the original substrate, including its physical and wetness masks.
SITE = """    float2 vlGridUV = (clamp(vlP,-512.,512.)*.5+256.5)/513.;
    float4 vlSite = VlCanopy.SampleLevel(VgFieldSampler,vlGridUV,0.);
    float vlDrop = smoothstep(.018,.58,vlSite.x+vlSite.y);"""
NEAR = "float vlNear = 1.-smoothstep(.005,.016,vlWidth);"
APRON = "vcDryLand*veApron*(1.-vcMask)*(.78+.22*vbBar)"
# The dry chips must come back as soon as their covering detail leaves,
# including when only the coarse mips are resident. The tint fades later.
BROKEN = APRON+"*(1.-vmHold*vlNear)"
RETAIN = """
// On gentle woodland benches only, shed material can lodge between
// outcrops or over fine silt. Do not extend it onto a moving beach, a
// fitted wet toe, a cliff or a talus deposit. Stable XY only.
float vmBudget = step(.999,CanopyValid)*saturate(LitterMix)*vkMix*inland
               *(1.-vcMask)*(1.-smoothstep(.08,.24,veSlope));
float vmRoom = max(0.,vmBudget-vlLayer);
float vmHold = step(.5,HumusCover)*saturate(LitterRetention)*smoothstep(.015,.18,vmRoom)
             *smoothstep(.35,.64,vkH.x-.25*vkH.y)
             *(1.-smoothstep(.035,.10,veSlope))*(1.-smoothstep(.08,.27,veSite.y))
             *(1.-smoothstep(.50,.52,veSite.w))*(1.-smoothstep(0.,.01,max(gravel,soak)))
             *(1.-smoothstep(0.,.05,max(sandMask,vcMask)))
             *smoothstep(3.86,4.42,heightM)*(1.-smoothstep(.018,.045,vlWidth));
float4 vlSite = 0.;
[branch] if (vlLayer>0. || vmHold>0.)
{
    float2 vlGridUV = (clamp(vlP,-512.,512.)*.5+256.5)/513.;
    vlSite = VlCanopy.SampleLevel(VgFieldSampler,vlGridUV,0.);
}
float vlDrop = smoothstep(.018,.58,vlSite.x+vlSite.y);
// Leave windows of exposed mineral. No parent litter means no extension.
vmHold *= vmBudget*smoothstep(.06,.50,vlSite.x+vlSite.y)*(1.-vlSite.w)
        *clamp(.78+.31*field.x-.22*field.y+.13*bedTilt.x,.48,.90);
vlLayer += vmHold*vmRoom;
"""


def derive(swale):
    # The Swale and Drift inputs deliberately have different digests.
    # Apply the same near edits without ever exchanging their field maps.
    code = replace_once(reviewed(swale,BASE),Wood.UNDER,Wood.HABITAT)
    code = replace_once(code,TINT,FADE)
    code = replace_once(code,Wood.COLOUR,"")
    code = replace_once(code,Wood.READS,Wood.PATCH)
    code = replace_once(code,SITE,"")
    code = replace_once(code,NEAR,RETAIN+NEAR)
    return replace_once(code,APRON,BROKEN)

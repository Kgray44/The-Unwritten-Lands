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
PARAMS = Wood.PARAMS
# The near pages use the longer screen axis (vlWidth). Taper their tint
# over the same width range as the distant relief, including grazing views.
# Keep habitat selection independent of view and relief strength.
TINT = ".44*vmGround*(1.-vlDrop)"
FADE = TINT+"*(1.-smoothstep(.045,.121,vlWidth))"


def derive(swale):
    # The Swale and Drift inputs deliberately have different digests.
    # Apply the same near edits without ever exchanging their field maps.
    code = replace_once(reviewed(swale,BASE),Wood.UNDER,Wood.HABITAT)
    code = replace_once(code,TINT,FADE)
    code = replace_once(code,Wood.COLOUR,"")
    return replace_once(code,Wood.READS,Wood.PATCH)

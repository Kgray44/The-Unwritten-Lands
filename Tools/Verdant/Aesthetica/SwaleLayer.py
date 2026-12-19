"""Restore resolved landscape relief. Identical map slots and mask code."""
if __package__:
    from . import DriftLayer
    from .Ridge import reviewed
    from .Surfaces import replace_once
else:
    import DriftLayer
    from Ridge import reviewed
    from Surfaces import replace_once

BASE = "c1c01b0db7058428574a8cd18a248780c93645248ca8e2718d3df2b3f1ec042b"
OLD = "float2 vrD = .10*"
NEW = "float2 vrD = .80*"
PARAMS = DriftLayer.PARAMS


def derive(litter):
    source = reviewed(DriftLayer.derive(litter),BASE)
    # Decode true centred differences of the new, deeper soil profile.
    # The 0.80 scale must be paired with T_Swale_Field, never T_Drift_Field.
    return replace_once(source,OLD,NEW)

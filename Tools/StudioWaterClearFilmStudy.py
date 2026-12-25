"""One physically motivated Single Layer Water study: remove clear film BRDF
weight, retain native volume, foam/sparkle, normals and geometry. No native run.
"""
from hashlib import sha256
import math
ORIGINAL_PACKAGE="/Game/UnwrittenLands/Environment/M_RiverOutlet"
DERIVATIVE_PACKAGE="/Game/UnwrittenLands/Environment/M_StudioInlandWaterClearFilmStudy"
ORIGINAL_ASSET_SHA="d201eff9926d2000ab6f883f48d8b4f57110a2f4dd9c9b2636a096317c018738"
ORIGINAL_CODE_SHA="5fe15a28ac3adae0848035261161bdf28dda0d4aa091c82e852f512acbd0f904"
BEFORE="SurfaceOpacity = saturate(.10+.13*water+foam*.71+.31*sparkle);"
AFTER="SurfaceOpacity = saturate(foam*.71+.31*sparkle);"
def original_normalize(s):return s.replace("\r","").strip()
def patch(code):
    code=original_normalize(code)
    if sha256(code.encode()).hexdigest()!=ORIGINAL_CODE_SHA or code.count(BEFORE)!=1:
        raise ValueError("Unexpected original actual surface graph")
    return code.replace(BEFORE,AFTER)
def graph_differences(original,duplicate,allow_surface_patch=True):
    ignored={"raw_expression_names"}
    if allow_surface_patch:ignored.add("source_code_sha256")
    return {k:{"original":original.get(k),"duplicate":duplicate.get(k)} for k in sorted((original.keys()|duplicate.keys())-ignored) if original.get(k)!=duplicate.get(k)}
def surface_weight(depth_m,foam,sparkle,trial):
    if not all(math.isfinite(x) and x>=0 for x in (depth_m,foam,sparkle)):raise ValueError("Finite nonnegative inputs")
    return max(0.,min(1.,(0. if trial else .1+.13*min(depth_m/.11,1.))+.71*foam+.31*sparkle))
def direct_extinction(depth_m,cos_in_water=1.):
    """Analytic unscattered one-way survival, not actual scene radiance;
    no calibrated inland scattering claim. Existing source inverse cm."""
    if not math.isfinite(depth_m) or not 0<=depth_m or not 0<cos_in_water<=1:raise ValueError("Valid path")
    return tuple(math.exp(-100*depth_m/cos_in_water*(a+s)) for a,s in zip((.0033,.0016,.0011),(.00012,.00038,.00044)))

"""One reviewable change to the promoted creek material. No engine imports."""
from hashlib import sha256
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[4]
ASSET = "Content/UnwrittenLands/Environment/M_CreekFacets.uasset"
BINARY = "134516bad9265934563ada610cb23eb284e987b2f8645eda4fdd4d5b279f9047"
SURFACE = "921807580260fb602b2ebf046407aea1f5b8d09bb6686b290f10f43d0c920fee"
RISE = "5bbfbf50df03520c5af7750d342398acffd38d35c847f35db01b74d3f7abc6d0"
LIMITS = {"fixed": ".34", "age": ".094+.242*age"}
ARMS = ("control", *LIMITS)


def stock():
    sys.path.insert(0, str(ROOT/"Tools"))
    try:
        from CreekRain import drifting, impacts
        from CreekFacets import arcs
        from DriftingWake import candidate
        from Estuary import shade, displacement
        from Glints import glints
        from RillMaterial import surface_code
        from Streamers import streamers
        from Storm import storm
        from TestRillShader import footfalls
    finally:
        sys.path.pop(0)
    rings = footfalls()
    stream = streamers(candidate(shade(surface_code(rings)), rings), rings)
    base = storm(glints(stream, rings), rings)
    code = arcs(drifting(impacts(base, rings)))
    rise = displacement()
    if sha256(code.encode()).hexdigest() != SURFACE or sha256(rise.encode()).hexdigest() != RISE:
        raise ValueError("Review changed Facets surface or displacement")
    return code, rise


def verify_binary(path):
    """Read-only check for the reviewed hydrated package, never hydrate it here."""
    if path.stat().st_size != 42272:
        raise ValueError("Expected the reviewed native asset, not a pointer")
    blob = path.read_bytes()
    if (sha256(blob).hexdigest() != BINARY
            or any(blob.count(text.encode()+b"\0") != 1 for text in stock())):
        raise ValueError("Review changed Facets asset")


def rain_block(code):
    start = code.index("float rain =")
    return code[start:code.index("// The disturbance travels", start)]


def variant(source, arm):
    if sha256(source.encode()).hexdigest() != SURFACE or arm not in ARMS:
        raise ValueError("Unreviewed shader or arm")
    if arm == "control":
        return source
    start = source.index("        float radius = sqrt(dot(local,local)+.000009);")
    end = source.index("        axis = .8*axis+.6*tangent;", start)
    # Keep the regularizer only in the shaded radius. Rotation must happen
    # even when the entire first layer is out of range.
    body = source[start:end].replace("dot(local,local)", "ringD2")
    gate = f"""        float ringD2 = dot(local,local);
        float ringLimit = {LIMITS[arm]};
        [branch] if (life>0. && ringD2<ringLimit*ringLimit)
        {{
"""
    return (source[:start]+gate+"".join("    "+line for line in body.splitlines(True))
            +"        }\n"+source[end:])

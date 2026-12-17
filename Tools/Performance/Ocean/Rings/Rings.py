"""One reviewable change to the promoted creek material. No engine imports."""
from hashlib import sha256
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[4]
ASSET = "Content/UnwrittenLands/Environment/M_CreekFacets.uasset"
OUTLET = "Content/UnwrittenLands/Environment/M_RiverOutlet.uasset"
OUTLET_BINARY = "0305fb1987d9ecbcc69504523e562192cff0211f4dacc853bd4d5fb949f89514"
BLEND_BINARY = "a0fb3908bc3d80c4af324982f03dc1c2d32cbab3743576731af7d62200c84d66"
BLEND_SURFACE = "5fe4e0bc101ca130107556990de0bc99795193f60f2ba4b3425b830752d0a700"
DEFAULTS = {"OutletGradeBlend": .93, "OutletGlossBlend": .9}
RUNOFF_BINARY = "f2d5a0ff20e94046b2d3430ed0a2650c539e57efbda81c03f289073d3e6170c1"
RUNOFF_SURFACE = "57d60405378707ebcb1a49cb60b803e9940f35af9cb66f47a7b35a0da630f51a"
RUNOFF_RISE = "56c0e7b2b66ce609619ab847a6c38f8149715f3eb7262ebaa870380aafde2f78"
OUTLET_RISE = "ca0c7d1d1bc82beb19e4e850ce63f1bb6f6b02ca55ef56faac3e6841f79b1fef"
BINARY = "134516bad9265934563ada610cb23eb284e987b2f8645eda4fdd4d5b279f9047"
SURFACE = "921807580260fb602b2ebf046407aea1f5b8d09bb6686b290f10f43d0c920fee"
RISE = "5bbfbf50df03520c5af7750d342398acffd38d35c847f35db01b74d3f7abc6d0"
LIMITS = {"fixed": ".34", "age": ".094+.242*age"}
ARMS = ("control", *LIMITS)


def stock(*, outlet=False, blend=False, runoff=False):
    if (blend and not outlet) or (runoff and not blend):
        raise ValueError("Lighting controls require the river outlet")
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
        if outlet:
            from RiverMouth import surface
            if blend:
                from RiverMouth import BLEND_DEFAULTS, creek_light
    finally:
        sys.path.pop(0)
    rings = footfalls()
    stream = streamers(candidate(shade(surface_code(rings)), rings), rings)
    base = storm(glints(stream, rings), rings)
    code = arcs(drifting(impacts(base, rings)))
    rise = displacement()
    if sha256(code.encode()).hexdigest() != SURFACE or sha256(rise.encode()).hexdigest() != RISE:
        raise ValueError("Review changed Facets surface or displacement")
    if outlet:
        rise = surface(rise, True)
        if sha256(rise.encode()).hexdigest() != (RUNOFF_RISE if runoff else OUTLET_RISE):
            raise ValueError("Review changed river outlet displacement")
        if blend:
            updated = creek_light(code)
            expected = RUNOFF_SURFACE if runoff else BLEND_SURFACE
            if (BLEND_DEFAULTS != DEFAULTS or sha256(updated.encode()).hexdigest() != expected
                    or rain_block(updated) != rain_block(code)):
                raise ValueError("Review changed lighting controls or rain block")
            code = updated
    return code, rise


def verify_binary(path, *, outlet=False, blend=False, runoff=False):
    """Read-only check for the reviewed hydrated package, never hydrate it here."""
    size, digest = (43121, OUTLET_BINARY) if outlet else (42272, BINARY)
    if blend:
        if not outlet:
            raise ValueError("Unexpected lighting controls")
        size, digest = (46687, RUNOFF_BINARY) if runoff else (45115, BLEND_BINARY)
    if path.stat().st_size != size:
        raise ValueError("Expected the reviewed native asset, not a pointer")
    blob = path.read_bytes()
    if (sha256(blob).hexdigest() != digest
            or any(blob.count(text.encode()+b"\0") != 1
                   for text in stock(outlet=outlet, blend=blend, runoff=runoff))):
        raise ValueError("Review changed creek asset")


def rain_block(code):
    start = code.index("float rain =")
    return code[start:code.index("// The disturbance travels", start)]


def variant(source, arm):
    if sha256(source.encode()).hexdigest() not in (SURFACE, BLEND_SURFACE, RUNOFF_SURFACE) or arm not in ARMS:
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

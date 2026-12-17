"""Check the separate 052 camera-local readings after paired Tempest capture."""
import re


def control(command, enabled, *, facet_saved=False, outlet_saved=False):
    flags = [v.strip('"') for v in command.split() if "-creeklenspair" in v.lower()]
    if flags != (["-CreekLensPair"] if enabled else []):
        raise ValueError("Mismatched creek camera diagnostic")
    facets = [v.strip('"') for v in command.split() if "-facet" in v.lower()]
    if (facet_saved and not enabled) or facets != (["-FacetSaved"] if facet_saved else []):
        raise ValueError("Mismatched saved Facets material selector")

    outlets = [v.strip('"') for v in command.split() if "-outlet" in v.lower()]
    if (outlet_saved and (not enabled or facet_saved)) or outlets != (["-OutletSaved"] if outlet_saved else []):
        raise ValueError("Mismatched saved river outlet selector")


def verify(text):
    marks = list(re.finditer(r"GENESIS_LENS[^\r\n]*", text))
    if (len(marks) != 3 or marks[-1].group().strip() != "GENESIS_LENS PASS distinct local creek material inputs"
            or not text.index("Capture Ended. Writing CSV") < marks[0].start()
            or marks[-1].start() >= text.index("GENESIS_PAIR PASS local listen server and remote client")):
        raise ValueError("Expected two camera readings after the timed route")
    result = {}
    for role, mark in zip(("host", "peer"), marks):
        # The eye structure contains a private address and coordinates. No
        # arbitrary strings from the log are allowed into the public report.
        m = re.fullmatch(rf"GENESIS_LENS view={role} time=\d{{1,7}}\.\d{{3}} eye=<[^<>]{{1,384}}> "
                         r"field=([01]\.\d{4}) material=([01]\.\d{4}) expected_specular=([01]\.\d{5})",
                         mark.group().strip())
        if not m:
            raise ValueError("Missing or malformed camera sample")
        field, material, specular = map(float, m.groups())
        # Core accepts scalar parameters within .001 of .21 and .42.
        # Include the separate material and expected-specular rounding errors.
        lo = .209 * (1.-.421*(material+.00005))-.000005
        hi = .211 * (1.-.419*(material-.00005))+.000005
        if max(field, material) > 1. or not lo <= specular <= hi:
            raise ValueError("Invalid rain or calculated specular")
        result[role] = dict(field=field, material=material, calculated_specular=specular)
    if result["peer"]["material"]-result["host"]["material"] < .04-.0001:
        raise ValueError("Missing creek material separation")
    return result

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


def runoff(text, *, outlet_saved=False, wren=False):
    """Validate each rounded 062 reading against the same dry flow interval."""
    marks = list(re.finditer(r"GENESIS_JET_LENS[^\r\n]*", text))
    foam = list(re.finditer(r"GENESIS_FOAM_LENS[^\r\n]*", text))
    if foam and (len(foam) != 2 or not marks):
        raise ValueError("Incomplete post-capture foam observations")
    if not marks:
        return None
    cameras = list(re.finditer(r"GENESIS_LENS view=(?:host|peer)\b", text))
    if not outlet_saved or len(marks) != 2 or len(cameras) != 2:
        raise ValueError("Expected two outlet jet readings")
    end = text.index("Capture Ended. Writing CSV")
    expected = .22997 if wren else .23207
    low, high = expected-.000005, expected+.000005
    result = {}

    def supply(wet):
        return (1.+.2*wet)*(1.+.125*wet)

    for mark, camera, role in zip(marks, cameras, ("host", "peer")):
        m = re.fullmatch(rf"GENESIS_JET_LENS view={role} wet=([01]\.\d{{4}}) "
                         r"flow=(0\.\d{5}) dry=(0\.\d{5})", mark.group().strip())
        if (not m or not end < mark.start() < camera.start()
                or camera.group() != "GENESIS_LENS view="+role):
            raise ValueError("Missing or misplaced post-capture jet reading")
        wet, flow, dry = map(float, m.groups())
        if wet > 1 or dry != expected:
            raise ValueError("Unexpected runoff or dry discharge")
        # Wetness is printed to four decimals and the two rates to five.
        # Supply increases on [0,1]. Intersect possible dry-rate intervals.
        low = max(low, (flow-.000005)/supply(min(1., wet+.00005)))
        high = min(high, (flow+.000005)/supply(max(0., wet-.00005)))
        if low > high+1e-12:
            raise ValueError("Inconsistent wet supply")
        result[role] = dict(wet=wet, flow_m3_s=flow, dry_m3_s=dry)
        if foam:
            sample = foam[len(result)-1]
            join = re.fullmatch(rf"GENESIS_FOAM_LENS view={role} runoff=([01]\.\d{{4}}) "
                                r"join=([01]\.\d{4})", sample.group().strip())
            if not join or not end < sample.start() < mark.start():
                raise ValueError("Missing or misplaced post-capture foam reading")
            rise, amount = map(float, join.groups())
            # The two inputs agree within 1e-5 before rounding to four places.
            if rise > 1 or abs(rise-wet) > .000101 or not 0 < amount <= 1:
                raise ValueError("Inconsistent foam runoff or join")
            if role == "peer" and amount != result["host"]["foam_join"]:
                raise ValueError("Different foam controls")
            result[role].update(foam_runoff=rise, foam_join=amount)
        end = camera.start()
    return result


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

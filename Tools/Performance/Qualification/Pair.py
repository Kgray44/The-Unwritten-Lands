"""Bind one completed Companion.py paired PIE log to its UE profile by private ID."""
import re

from .Capture import SHOT, audit, check_steady, exclude_staging
from . import FirTrial, LensEvidence, MeadowPulse, ReachEvidence
from Tools.Performance.Observatory import ViewEvidence


def flow_control(command):
    # Companion tests an exact-case substring. Reject malformed selectors,
    # including a matching substring inside an unrelated argument.
    tokens = [s.strip('"') for s in command.split() if "-creekflowpair" in s.lower()]
    if tokens and tokens != ["-CreekFlowPair"]:
        raise ValueError("Ambiguous bank-current control")
    return bool(tokens)


def require_flow(command, enabled):
    if flow_control(command) != enabled:
        raise ValueError("Mismatched bank-current control")


def paired_recipe(text, *, outlet_saved=False, fir_trial=False):
    # Keep the outlet opt-in. A v5 grid hash alone cannot identify the bed. The
    # standard route builds the preview and both PIE worlds before joining.
    islands = list(re.finditer(r"GENESIS_ISLAND\b[^\r\n]*", text))
    if len(islands) != 3 or islands[-1].start() >= text.index("GENESIS_PAIR joined "):
        raise ValueError("Expected three pre-join island builds")
    recipes = {"84252641": 5} if outlet_saved else {"65c76b9b": 3, "6670f321": 4}
    if fir_trial:
        recipes = {"6670f321": 4, "84252641": 5}
    observed = []
    for island in islands:
        match = re.match(r"GENESIS_ISLAND digest=([0-9a-f]{8}) vertices=66049\b", island.group())
        if not match or match[1] not in recipes:
            raise ValueError("Unknown reference island")
        observed.append(recipes[match[1]])
    if len(set(observed)) != 1:
        raise ValueError("Mixed reference islands")
    return observed[0]


def bank_receipt(command, text, creek, recipe):
    observed = list(re.finditer(r"GENESIS_BANK_PAIR[^\r\n]*", text))
    if not flow_control(command) and not observed:
        return None
    if not flow_control(command) or len(observed) != 1 or not creek or "-CreekPair" not in command.split():
        raise ValueError("Missing or mixed bank-current route")
    receipt, = observed
    result = re.fullmatch(r"GENESIS_BANK_PAIR PASS wet=(\d{1,6}) reverse=(\d{1,6})(?: dry=(\d{1,6}))?",
                          receipt.group().strip())
    if not result or not text.index("GENESIS_CREEK_PAIR PASS") < receipt.start() < text.index("GENESIS_PAIR joined "):
        raise ValueError("Invalid bank-current receipt")
    wet, reverse = int(result[1]), int(result[2])
    dry = int(result[3]) if result[3] is not None else None
    # 36 noncentral offsets from -360 through +360 cm per eligible segment.
    if not (0 < reverse <= wet and 100 < wet <= 36*creek["midpoints"] and
            creek["midpoints"] < creek["nodes"]):
        raise ValueError("Invalid bank-current counts")
    if dry is None and recipe == 3:
        return dict(wet=wet, reverse=reverse)
    if dry is None or dry <= 100 or wet+dry > 36*creek["midpoints"]:
        raise ValueError("Missing or invalid dry bank count")
    return dict(wet=wet, reverse=reverse, dry=dry)


def require_glints(command, control):
    # Companion checks a case-sensitive substring. A malformed or hidden
    # selector could otherwise swap materials while looking like a stock run.
    tokens = [s.strip('"') for s in command.split() if "-glintcontrol" in s.lower()]
    if tokens != (["-GlintControl"] if control else []):
        raise ValueError("Mismatched material control")


def require_grass(command, enabled):
    # Companion.py uses a substring switch in the editor before starting PIE.
    flags = [s.strip('"') for s in command.split() if "-fieldgrass" in s.lower()]
    if flags != (["-FieldGrassControl"] if enabled else []):
        raise ValueError("Mismatched grass control")
    if re.search(r"-(?:MeadowChance|MeadowPace|MeadowWork|MeadowNativeLOD|StoneAudit)", command, re.I):
        raise ValueError("Keep meadow diagnostics separate")


def outlet_meadow(text, field_grass, steady=None):
    # Only an editor assignment is observable. Do not infer a live material.
    controls = list(re.finditer(r"GENESIS_PAIR_CONTROL[^\r\n]*", text))
    if field_grass:
        islands = [m.start() for m in re.finditer(r"GENESIS_ISLAND\b", text)]
        if (len(controls) != 1 or controls[0].group().strip() != "GENESIS_PAIR_CONTROL grass=M_FieldGrass"
                or len(islands) != 3 or not islands[0] < controls[0].start() < islands[1]):
            raise ValueError("Missing pre-PIE grass assignment")
    elif controls:
        raise ValueError("Unexpected grass assignment")
    start = text.index("Capture started. CSV ID:")
    stop = text.index("Capture Ended. Writing CSV")
    opening, = re.finditer(r"GENESIS_MEADOW eye=-325/0 [^\r\n]*", text)
    overlap, = re.finditer(r"GENESIS_PAIR_MEADOW[^\r\n]*", text)
    settled = re.fullmatch(r"GENESIS_MEADOW eye=-325/0 tiles=48 batches=48 patches=([1-9]\d{0,5}) lod_scale=0\.70",
                           opening.group().strip())
    counts = re.fullmatch(r"GENESIS_PAIR_MEADOW host=(\d{1,3}) peer=(\d{1,3}) shared=(\d{1,3})",
                          overlap.group().strip())
    ordered = (opening.start() < overlap.start() < start if steady else
               start < opening.start() < overlap.start() < stop)
    if not (settled and counts and ordered):
        raise ValueError("Missing or misplaced meadow observations")
    host, peer, shared = map(int, counts.groups())
    if not 0 < shared <= min(host, peer):
        raise ValueError("Invalid meadow overlap")
    return dict(opening_patches=int(settled[1]), host=host, peer=peer, shared=shared,
                editor_assignment="M_FieldGrass" if field_grass else None, resolved_material=None)


def outfit(text, enabled, classic=False):
    if enabled and classic:
        raise ValueError("Mixed walker selectors")
    if not (enabled or classic):
        if "GENESIS_OUTFIT" in text or "GENESIS_ROCK_FLOW" in text:
            raise ValueError("Use the separate Wren route")
        return None
    before, after = text.split("GENESIS_PAIR joined ")
    expected = []
    roles = [3, 1, 3, 2]
    for index, role in enumerate(roles):
        expected.append(f"GENESIS_EXPLORER installed pawn=BP_ThirdPersonCharacter_C_{index//2} role={role}")
        if enabled:
            expected.append(f"GENESIS_OUTFIT Wren Ridge Welt role={role}")
    pattern = r"GENESIS_(?:EXPLORER|OUTFIT)[^\r\n]*"
    if re.findall(pattern, before) != expected or re.search(pattern, after):
        raise ValueError("Missing or mixed Wren installations")
    return dict(outfit="ClassicWalker" if classic else "Wren Ridge Welt", local_roles=roles,
                rock_candidates=1, discharge_m3_s=.22997)


def walker_route(text, settled):
    """A single logged eye distance per world, never a matched camera path."""
    def unique(prefix):
        matches = list(re.finditer(re.escape(prefix)+r"[^\r\n]*", text))
        if len(matches) != 1:
            raise ValueError("Missing or ambiguous walker route record")
        return matches[0]

    bank = unique("GENESIS_BANK_PAIR PASS ")
    join = unique("GENESIS_PAIR joined ")
    start = unique("Capture started. CSV ID:")
    camera = unique("GENESIS_PAIR server_cm")
    stop = unique("Capture Ended. Writing CSV")
    if not bank.start() < join.start() < start.start() < camera.start() < stop.start():
        raise ValueError("Invalid camera or bank timing")
    if settled:
        marker = unique("GENESIS_PAIR settled")
        if (marker[0] != "GENESIS_PAIR settled callbacks=2" or
                not join.start() < marker.start() < start.start()):
            raise ValueError("Missing two-callback separation")
    elif "GENESIS_PAIR settled" in text:
        raise ValueError("Unexpected settled route")
    m = re.fullmatch(r"GENESIS_PAIR server_cm=(\d{1,7}\.\d) discrepancy_cm=(\d{1,7}\.\d) "
                     r"host_gap_cm=(\d{1,7}\.\d) peer_gap_cm=(\d{1,7}\.\d)", camera[0])
    if not m or float(m[3]) <= 200 or float(m[4]) >= 120:
        raise ValueError("Invalid third-person host or first-person peer")
    return dict(settled_callbacks=2 if settled else 0, server_cm=float(m[1]), discrepancy_cm=float(m[2]),
                host_gap_cm=float(m[3]), peer_gap_cm=float(m[4]))


def evidence(log, *, reach=None, glint_control=False, creek_lens=False, shadow_pulse=False,
             drift_probe=False, fir_arm=None, view_audit=False, facet_saved=False, outlet_saved=False,
             field_grass=False, meadow_pulse=False, steady=None, wren=False, classic=False, settled=False,
             windward_v7=False):
    if log.stat().st_size > 64 << 20:
        raise ValueError("Use one bounded log")
    with log.open(encoding="utf-8-sig", errors="replace") as stream:
        text = stream.read()
    rocks = wren or classic
    if settled and not rocks:
        raise ValueError("Use an explicit walker selector with the settled control")
    if rocks and (not outlet_saved or fir_arm is not None):
        raise ValueError("Wren requires the obstacle outlet")
    wardrobe = outfit(text, wren, classic)
    if re.search(r"GENESIS_(?:PAIR (?:FAIL|DEFER)|REVIEW YIELD)|LogPython: Error:|Fatal error|"
                 r"Ensure condition failed|video memory has been exhausted|marking job queue overflow|"
                 r"missing usage flag Nanite|Default Material will be used|Failed to compile Material|"
                 r"LogScreenshot:|Screenshot (?:saved|taken)", text, re.I):
        raise ValueError("Yield, capture or diagnostic in route log")

    def one(pattern):
        found = re.findall(pattern, text)
        if len(found) != 1:
            raise ValueError("Missing or repeated Companion evidence")
        return found[0]

    command = one(r"LogInit: Command Line: (.*)")
    if windward_v7:
        if (not (view_audit and wren and settled and outlet_saved and drift_probe and creek_lens)
                or reach != "audit" or shadow_pulse or meadow_pulse or steady or field_grass or glint_control
                or facet_saved or command.split().count("-PerceptionAudit") != 1):
            raise ValueError("Windward v7 requires the settled Wren perception observer")
    elif re.search("GENESIS_OBSERVER_WORLD", text, re.I):
        raise ValueError("Unexpected world observer in legacy pair")
    if meadow_pulse and (not outlet_saved or field_grass or shadow_pulse):
        raise ValueError("Separate the meadow visibility diagnostic")
    require_grass(command, field_grass)
    if field_grass and (not outlet_saved or glint_control or fir_arm is not None):
        raise ValueError("Use the grass control with the isolated outlet route")
    FirTrial.control(command, fir_arm)
    ViewEvidence.control(command, view_audit)
    if not view_audit and ViewEvidence.TAG in text:
        raise ValueError("Use the paired camera observer reader")
    if fir_arm is not None and (reach is not None or glint_control or creek_lens or shadow_pulse or
                                drift_probe or flow_control(command)):
        raise ValueError("Use an isolated fir experiment")
    exclude_staging(text, creek_lens=creek_lens, shadow_pulse=shadow_pulse, meadow_pulse=meadow_pulse,
                    steady=steady, classic=classic, settled=settled)
    check_steady(command, steady)
    LensEvidence.control(command, creek_lens, facet_saved=facet_saved, outlet_saved=outlet_saved)
    require_glints(command, glint_control)
    controls = list(re.finditer(r"GENESIS_PAIR_CONTROL[^\r\n]*", text))
    if glint_control:
        if (len(controls) != 1 or controls[0].group().strip() != "GENESIS_PAIR_CONTROL creek=M_CreekGlints"
                or controls[0].start() <= text.index("LogInit: Command Line: ")
                or controls[0].start() >= text.find("GENESIS_PAIR joined ")):
            raise ValueError("Missing or mixed material confirmation")
    elif controls and not field_grass:
        raise ValueError("Unexpected material control")
    ReachEvidence.control(command, reach, shadow_pulse=shadow_pulse, drift_probe=drift_probe,
                          meadow_pulse=meadow_pulse, steady=steady, classic=classic, settled=settled)
    if reach is None and "GENESIS_REACH" in text:
        raise ValueError("Use the reach diagnostic reader")
    if SHOT.search(command) or "-pairaudit" not in command.lower().split():
        raise ValueError("Expected isolated paired timing route")
    capture = one(r"Capture started\. CSV ID: ([0-9a-fA-F]{32})\b")
    ended = one(r"Capture Ended\. Writing CSV")
    passed = one(r"GENESIS_PAIR PASS local listen server and remote client")
    closed = one(r"Log file closed,")
    start = text.index("Capture started. CSV ID:")
    if not (start < text.index(passed) < text.index(closed) and start < text.index(ended) < text.index(closed)):
        raise ValueError("Invalid capture, pass and close order")
    # Preserve separate boulder batches. No inference of collision or visibility
    # from mesh identity. Compare actual observations, even on equal lattice hashes.
    batches = one(r"GENESIS_PAIR joined host=2 peer=2 local=True remote=True [^\n]*?grove=\[([^\]]+)\]")
    if text.index("GENESIS_PAIR joined ") > start or not re.fullmatch(
            r"\('\w+', \d+\)(?:, \('\w+', \d+\))*", batches):
        raise ValueError("Incomplete join or malformed grove")
    counts = re.findall(r"\('(\w+)', (\d+)\)", batches)
    if not counts or any(int(n) <= 0 for _, n in counts):
        raise ValueError("Invalid grove")
    trees = [int(n) for name, n in counts if name == "SM_FirNanite"]
    if len(trees) != 1:
        raise ValueError("Expected one Nanite fir batch")
    quality = None
    if "-expectbalanced" in command.lower().split() or "GENESIS_PAIR_BALANCED" in text:
        quality = list(map(int, one(r"GENESIS_PAIR_BALANCED settings=\[(\d+(?:, \d+){4})\]").split(", ")))
        original, restored = one(r"GENESIS_PAIR_RESTORE original=\[([\d, ]+)\] restored=\[([\d, ]+)\]")
        if quality != [2] * 5 or original != restored:
            raise ValueError("Unexpected quality groups or failed restoration")
    creek = None
    if "-creekpair" in command.lower().split() or "GENESIS_CREEK_PAIR" in text:
        nodes, hits = one(r"GENESIS_CREEK_PAIR PASS nodes=(\d+) midpoints=(\d+)")
        creek = dict(nodes=int(nodes), midpoints=int(hits))
    swash = None
    if "GENESIS_SWASH_PAIR" in text:
        wet, dry = one(r"GENESIS_SWASH_PAIR PASS wet=(\d+) dry=(\d+)")
        swash = dict(wet=int(wet), dry=int(dry))
    meadow = None
    if "GENESIS_PAIR_MEADOW" in text:
        meadow = int(one(r"GENESIS_PAIR_MEADOW host=\d+ peer=\d+ shared=(\d+)"))
    if windward_v7:
        from ..Perception import Windward
        outlet = Windward.paired(text)
        recipe = 7
    else:
        recipe = paired_recipe(text, outlet_saved=outlet_saved, fir_trial=fir_arm is not None)
        outlet = None
    planting = None
    pulses = None
    if fir_arm is not None and recipe == 5:
        from . import Drainage
        if creek != dict(nodes=151, midpoints=132):
            raise ValueError("Expected outlet creek geometry in the 056 fir comparison")
        Drainage.paired(text, fir_only=True)
    elif outlet_saved:
        if (not drift_probe or not creek_lens or glint_control or reach != "audit"
                or (shadow_pulse and (field_grass or meadow_pulse or "GENESIS_RAIN_WATER" not in text))
                or not flow_control(command) or trees != [7666 if windward_v7 else 7357]
                or creek != dict(nodes=151, midpoints=132)):
            raise ValueError("Expected the isolated outlet and four observers")
        if not windward_v7:
            from . import Drainage
            outlet = Drainage.paired(text, wren=rocks)
        if rocks:
            wardrobe.update(walker_route(text, settled))
            outlet["classic" if classic else "wren"] = wardrobe
        planting = outlet_meadow(text, field_grass, steady)
        if meadow_pulse:
            pulses = MeadowPulse.receipts(command, text, planting, steady)
    elif drift_probe:
        if not creek_lens or recipe != 4 or glint_control or not flow_control(command) or trees != [7342]:
            raise ValueError("Expected v4 reach, margin, cloud and lens observers")
    elif creek_lens and (recipe != 4 or glint_control or reach is not None or flow_control(command)):
        raise ValueError("Expected an isolated v4 creek lens diagnostic")
    if not outlet_saved and reach is not None and recipe != (4 if reach == "audit" else 3):
        raise ValueError("Wrong reference island for the selected reach diagnostic")
    return capture, dict(firs=trees[0], quality_groups=quality, recipe=recipe, outlet=outlet,
                         fir_trial=FirTrial.verify(text, fir_arm, recipe, trees),
                         boulder_batches=sorted(int(n) for name, n in counts if name == "SM_BoulderFit"),
                         other_batches=sorted(int(n) for name, n in counts
                                              if name not in ("SM_BoulderFit", "SM_FirNanite")),
                         creek=creek, bank=bank_receipt(command, text, creek, recipe),
                         swash=swash, shared_meadow_tiles=meadow, outlet_meadow=planting, pulses=pulses,
                         post_capture_lens=LensEvidence.verify(text) if creek_lens else None,
                         post_capture_jet=LensEvidence.runoff(text, outlet_saved=outlet_saved, wren=rocks))


def check(log, profile, *, seen_ids=None, **options):
    capture, scene = evidence(log)

    def controls(line):
        require_grass(line, False)
        require_glints(line, False)
        require_flow(line, scene["bank"] is not None)
        ReachEvidence.control(line, None)

    result = audit(profile, expected_id=capture, check_command=controls, **options)
    if "PairAudit" not in result["flags"]:
        raise ValueError("CSV is missing PairAudit")
    if seen_ids is not None:
        if capture.upper() in seen_ids:
            raise ValueError("Repeated paired capture")
        seen_ids.add(capture.upper())
    result["paired_pie"] = scene
    return result

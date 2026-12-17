"""O11.11 offline contracts. Run as a module for the extended O10 recipe list.

assess checks one scenario's assertions from independently verified receipts. It
does not authenticate captures, infer avoided work or promote a candidate.
Only pass observed, current values. Use None for unsupported, stale, estimated
or ambiguous zero-filled CSV fields. Keep each view, client and channel separate.
"""
from datetime import datetime
from itertools import product
import json
import re

from Tools.FaceAudit import unknown
from Tools.Performance.Qualification import Capture, Compare, Routes

# Reference subset from guide 26. Verify actual transforms and settled weather.
STATIONARY = tuple(product(("Shallows", "Clearing", "Forest", "Forest edge", "Crosswind"),
                           Routes.FACES))
OBSERVER = ("disabled", "hidden", "visible")
PHYSICAL = ("unsafe_collision", "physical_deadline_misses", "state_mismatches",
            "camera_dependent_authority")
VISUAL = ("terrain_holes", "false_occlusions", "lost_indirect", "lost_audio")
# Same scope and population for each measurement. The four visibility counts
# come from separate observations. No subtraction, time sums or byte sums.
COMMON = """prepare_ms queue_ms asset_ready_ms activate_ms collision_ready_ms
register_ms retire_ms gc_ms unique_bytes shared_bytes pool_bytes peak_bytes
cache_hits evicted_bytes reloaded_bytes churn cancellations deadline_misses""".split()
VIEW = """relevance_ms hierarchy_ms prediction_ms occlusion_ms candidates culled
submitted actual_visible fallback_ms transitions rendered_frames presented_frames
generated_frames""".split()
NETWORK = "client_interest authority_union traffic_bytes corrections".split()

# Scenario, required independent assertions, exercise minimums and additional
# measurements. Minimums establish coverage, never an FPS or quality target.
ROUTES = {
    "P01": ("Stationary native and candidate across five scenes and all five faces",
            "settled_pose visual_detail native_work_compared", {"stationary_frames": 1}, ""),
    "P02": ("Instant 180-degree cut and repeated 360-degree turns",
            "continuous_proxy bounded_churn", {"cuts_180": 1, "turns_360": 2}, "reveal_ready_ms"),
    "P03": ("Backward walk, sidestep, sprint, jump and off-camera interaction",
            "same_support same_contacts safe_crossings",
            dict.fromkeys(("backward", "sidesteps", "sprints", "jumps", "offscreen_contacts"), 1), ""),
    "P04": ("Ridge and valley reveal", "horizon_present continuous_proxy",
            {"ridge_reveals": 1, "valley_reveals": 1}, "transition_ms"),
    "P05": ("First/third person, zoom, FOV change and camera obstruction",
            "origins matrices safety_independent", {"switches": 1, "zooms": 1, "fov_changes": 1,
                                                    "obstructions": 1}, ""),
    "P06": ("Reflective water with offscreen mountain, tree and emissive",
            "reflections gi sky_occlusion", {"offscreen_mountains": 1, "offscreen_trees": 1,
                                            "offscreen_emissives": 1}, ""),
    "P07": ("Moving sun, moon, storm wind and offscreen casters",
            "sun moon storm_wpo_bounds stable_shadows vsm_review", {"offscreen_casters": 1},
            "vsm_warnings vsm_cache_hits"),
    "P08": ("Occlude and reveal behind terrain and rocks",
            "stale_fallback safe_retirement", {"occlusions": 1, "reveals": 1, "stale_samples": 1}, ""),
    "P09": ("Teleport, new island, continue and legacy waymark",
            "ready_gate stale_jobs_rejected identity edits_retained",
            {"teleports": 1, "new_worlds": 1, "continues": 1, "legacy_visits": 1, "cancellations": 1}, ""),
    "P10": ("Opposite player views", "opposite_views shared_clock same_world host_union",
            {"players": 2, "distinct_views": 2, "client_interest": 1, "authority_union": 1}, ""),
    "P11": ("Separate, rejoin, late join, disconnect, inject lag and loss",
            "independent_clients separate_rejoin late_join disconnect lag loss wake no_duplicates",
            {"players": 2, "wakeups": 1, "client_interest": 1, "authority_union": 1, "traffic_bytes": 1}, ""),
    "P12": ("Dedicated server or equivalent authority fixture without camera",
            "authority physical_ready", {"authority_ticks": 1}, "render_views"),
    "P13": ("Fast turns with pending streams under GPU and RAM pressure",
            "gpu_pressure ram_pressure jobs_bounded bytes_bounded optional_deferred safe_fallback",
            {"pending_jobs": 1, "fast_turns": 1}, "peak_jobs"),
    "P14": ("Weather transition, dormant wake and offscreen sound",
            "phase_parity event_parity sound_continuity contact_continuity",
            {"weather_changes": 1, "wakeups": 1, "audible_sources": 1}, ""),
    "P15": ("Continuous travel and turns for 30 minutes, plus separate synthetic extent test",
            "continuous bounded_residency bounded_gc bounded_churn thermals fixed_active_envelope",
            {"travel_turn_s": 1800, "extent_small": 1, "extent_large": 2},
            "synthetic_small_ms synthetic_large_ms"),
    "P16": ("World Perception diagnostics, detached camera and separate clean photograph",
            "accurate_reasons reference_unchanged separate_photo clean_photo restored",
            {"detached_views": 1, "disabled_frames": 1, "hidden_frames": 1, "visible_frames": 1},
            "disabled_ms hidden_ms visible_ms"),
}


def counters(key):
    extra = ROUTES[key][3].split()
    return tuple(dict.fromkeys(COMMON + ([] if key == "P12" else VIEW)
                               + (NETWORK if key in ("P10", "P11", "P12") else [])
                               + list(ROUTES[key][2]) + extra + list(hazards(key))))


def hazards(key):
    return PHYSICAL + (("render_views",) if key == "P12" else VISUAL)


def required_metrics(key):
    _, _, minimum, extra = ROUTES[key]
    required = set(hazards(key)) | set(minimum) | set(extra.split())
    if key == "P02":
        required.update(("churn", "fallback_ms"))
    if key in ("P10", "P11"):
        required.update(NETWORK)
    return sorted(required)


def cases():
    for key, (route, checks, minimum, _) in ROUTES.items():
        yield dict(id=key, version=Routes.VERSION, route=route, check=checks.split(),
                   counters=counters(key), required=required_metrics(key), minimum=minimum.copy(), zero=hazards(key),
                   kind="authority" if key == "P12" else "timing",
                   stationary=STATIONARY if key == "P01" else (),
                   prediction_levels=("coarse", "detail") if key == "P04" else (),
                   observer_trials=OBSERVER if key == "P16" else ())


def matrix():
    yield from Routes.cases()
    yield from cases()


def prediction(horizon_ms, needed, ready_by_deadline, speculative, useful):
    """One view, horizon and representation level. Denominators are eligible
    newly needed regions and eligible speculative requests, respectively.
    """
    if not Compare.number(horizon_ms) or not horizon_ms:
        raise ValueError("Expected a positive prediction horizon")
    for count in (needed, ready_by_deadline, speculative, useful):
        if count is not None and (type(count) is not int or count < 0):
            raise ValueError("Invalid prediction count")

    def ratio(hits, total):
        if hits is None or total is None:
            return None
        if hits > total:
            raise ValueError("Prediction count exceeds eligible population")
        return hits / total if total else None

    return dict(horizon_ms=horizon_ms, needed=needed, ready_by_deadline=ready_by_deadline,
                speculative=speculative, useful=useful, recall=ratio(ready_by_deadline, needed),
                precision=ratio(useful, speculative))


def assess(key, checks, observed, *, stationary=(), forecasts=None):
    """Gate scenario coverage only. Missing evidence cannot hide observed failures.
    P01 takes individual verified (camera, face) pairs. P04 takes separate raw
    prediction() arguments by level. P15 synthetic timings stay out of the soak.
    """
    _, required, minimum, _ = ROUTES[key]
    names = required.split()
    if set(checks) - set(names) or set(observed) - set(counters(key)):
        raise ValueError("Unknown assertion or measurement")
    missing, failed = [], []
    for name in names:
        value = checks.get(name)
        if value is None:
            missing.append(name)
        elif type(value) is not bool:
            raise ValueError("Expected a reviewed boolean")
        elif not value:
            failed.append(name)
    for name, value in observed.items():
        if value is not None and (not Compare.number(value) or
                                  (not name.endswith(("_ms", "_s")) and type(value) is not int)):
            raise ValueError("Invalid observation " + name)
    for name in required_metrics(key):
        value = observed.get(name)
        if value is None or value < minimum.get(name, 0):
            missing.append(name)
        elif name in hazards(key) and value:
            failed.append(name)
    ratios = {}
    if key == "P01" and set(map(tuple, stationary)) != set(STATIONARY):
        missing.append("stationary_matrix")
    if key == "P04":
        for level in ("coarse", "detail"):
            raw = (forecasts or {}).get(level)
            if raw is not None:
                ratios[level] = prediction(**raw)
            if raw is None or ratios[level]["recall"] is None or ratios[level]["precision"] is None:
                missing.append(level)
    if (key == "P15" and observed.get("extent_large") is not None
            and observed.get("extent_small") is not None and observed["extent_large"] <= observed["extent_small"]):
        missing.append("larger_extent")
    return dict(id=key, scenario="FAIL" if failed else "NOT RUN" if missing else "PASS",
                failed=failed, missing=missing, prediction=ratios,
                measured={k: observed[k] for k in counters(key) if observed.get(k) is not None},
                unavailable=[k for k in counters(key) if observed.get(k) is None])


def timing_template(key):
    """P routes have their own ID. No aliases or edits to the O10 B registry."""
    if key not in ROUTES or key == "P12":
        raise ValueError("Expected a camera timing route")
    return Compare.template() | dict(route=key, observer=None, arm=None, display_mode=None, csv_sha256=None)


def timing_controls(runs):
    """Preflight *declared* O10 controls for one alternating series. Core must
    still verify actual files, provenance, independent endpoints and fidelity.
    Repeat separately per observer state, presentation mode, cold/warm and cap.
    """
    if len(runs) < 6 or len(runs) % 2:
        raise ValueError("Need three or more alternating pairs")
    first = runs[0]
    keys = Compare.CONTROLS + ["observer", "display_mode"]
    seen, revisions, previous = set(), {}, None
    for i, run in enumerate(runs):
        if (run.get("schema") != Capture.SCHEMA or run.get("version") != Routes.VERSION
                or run.get("route") not in ROUTES or run["route"] == "P12"
                or run.get("mode") not in Compare.MODES or run.get("observer") not in OBSERVER
                or run.get("display_mode") not in ("offscreen", "onscreen")
                or run.get("arm") != ("native", "candidate")[i % 2]
                or run.get("trace") != "UE CsvProfile"):
            raise ValueError("Invalid timing series")
        if any(unknown(run.get(k)) for k in Compare.PER_RUN):
            raise ValueError("Incomplete per-run evidence")
        for k in ("sha", "asset_digest", "scene_digest", "path_digest", "csv_sha256"):
            if not isinstance(run.get(k), str) or not re.fullmatch(
                    "[0-9a-f]{40}" if k == "sha" else "[0-9a-f]{64}", run[k]):
                raise ValueError("Invalid identity " + k)
        if run["csv_sha256"] in seen or revisions.setdefault(run["arm"], run["sha"]) != run["sha"]:
            raise ValueError("Repeated capture or unstable arm")
        seen.add(run["csv_sha256"])
        if not isinstance(run["captured_utc"], str) or not run["captured_utc"].endswith("Z"):
            raise ValueError("Use UTC timestamps")
        stamp = datetime.fromisoformat(run["captured_utc"])
        if previous is not None and previous >= stamp:
            raise ValueError("Expected chronological captures")
        previous = stamp
        if run["route"] == "P11" and (run["mode"] in ("pie", "paired_pie")
                                      or run.get("endpoint") not in ("host", "client")):
            raise ValueError("Independent endpoints required")
        if any(run.get(k) != "PASS" for k in ("admission", "outcome", "fidelity")) or any(
                run.get(k) is not False for k in ("adaptation", "screenshot", "contaminated")):
            raise ValueError("Unsafe, adaptive, unreviewed or contaminated")
        for k in keys:
            if (k not in run or (unknown(run[k]) and not (k == "boundaries" and run[k] == []))
                    or run[k] != first[k]):
                raise ValueError("Missing or different control " + k)
        for name in ("internal", "output", "viewport"):
            dims = run[name]
            if not isinstance(dims, list) or len(dims) != 2 or any(type(d) is not int or d <= 0 for d in dims):
                raise ValueError("Expected actual view dimensions")
        if (not isinstance(run["quality"], dict) or not all(map(Compare.number, run["quality"].values()))
                or not isinstance(run["boundaries"], list) or not all(map(Compare.number, run["boundaries"]))
                or type(run["trim"]) is not int or run["trim"] < 0 or type(run["seed"]) is not int
                or type(run["recipe"]) is not int or run["recipe"] < 0
                or any(not Compare.number(run[k]) for k in ("warmup_s", "trace_overhead_ms"))
                or any(not Compare.number(run[k]) or not run[k] for k in ("radius_m", "relief_m", "target_hz"))):
            raise ValueError("Invalid O10 controls")
        if not Compare.number(run["cap_hz"]) or any(
                type(run[k]) is not bool or (not run["cap_hz"] and run[k])
                for k in ("frame_generation", "dynamic_resolution", "vsync")):
            raise ValueError("Invalid cap or uncapped controls")


def pacing(engine_ms, target_hz, trim=5):
    """Preserve first-frame misses alongside the ordinary trimmed O10 window."""
    if (not Compare.number(target_hz) or not target_hz or type(trim) is not int
            or trim < 0 or len(engine_ms) <= 2 * trim
            or any(not Compare.number(v) or not v for v in engine_ms)):
        raise ValueError("Invalid engine frame window")
    return dict(first_ms=engine_ms[0], full=Capture.pace(engine_ms, target_hz),
                trimmed=Capture.pace(engine_ms[trim:len(engine_ms)-trim], target_hz))


if __name__ == "__main__":
    print(json.dumps(list(matrix()), indent=2))

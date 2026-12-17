"""Compare private JSON run manifests. Output is an allowlist of aggregates only."""
from datetime import datetime
import hashlib
import json
import math
import re
from statistics import median

from Tools.FaceAudit import unknown
from .Capture import audit, SCHEMA
from .Pair import check
from .Routes import ROUTES, VERSION

# Record observed scene identity separately from the recipe. For example a creek can
# affect the fir count without changing the visit digest.
CONTROLS = """route version mode endpoint engine build map asset_digest seed recipe radius_m relief_m
scene_digest path_digest weather perspective gpu cpu driver output viewport internal quality upscaler
dynamic_resolution frame_generation vsync cap_hz target_hz preset adaptation trace collector
power workload cache warmup_s trim boundaries""".split()
PER_RUN = """sha captured_utc trace_overhead_ms thermal memory admission outcome fidelity screenshot
contaminated csv""".split()
MODES = {"pie", "paired_pie", "editor_game", "packaged_development", "packaged_shipping"}


def template():
    return {k: None for k in CONTROLS + PER_RUN} | {
        "schema": SCHEMA, "version": VERSION, "boundaries": [], "trim": 5, "trace": "UE CsvProfile"}


def number(x):
    return type(x) in (float, int) and math.isfinite(x) and x >= 0


def validate(m):
    if not isinstance(m, dict) or m.get("schema") != SCHEMA:
        raise ValueError("Expected a versioned run object")
    missing = [k for k in CONTROLS + PER_RUN if k not in m or k != "boundaries" and unknown(m[k])]
    if missing:
        raise ValueError("Incomplete controls " + ", ".join(missing))
    if (m["route"] not in ROUTES or m["route"] == "B16" or m["version"] != VERSION
            or m["mode"] not in MODES or m["trace"] != "UE CsvProfile"):
        raise ValueError("Unsupported timing route, trace or mode")
    if m["route"] == "B13" and (m["mode"] in {"pie", "paired_pie"} or m["endpoint"] not in {"host", "client"}):
        raise ValueError("Independent endpoints required")
    if m["admission"] != "PASS" or m["outcome"] != "PASS" or any(
            m[k] is not False for k in ("screenshot", "contaminated", "adaptation")):
        raise ValueError("Unsafe, incomplete, adaptive or contaminated run")
    if m["fidelity"] != "PASS":
        raise ValueError("Equivalent-quality comparison requires fidelity review")
    if not re.fullmatch("[0-9a-f]{40}", m["sha"]):
        raise ValueError("Expected full source SHA")
    for key in ("asset_digest", "scene_digest", "path_digest"):
        if not re.fullmatch("[0-9a-f]{64}", m[key]):
            raise ValueError("Expected SHA256 for " + key)
    for key in ("viewport", "output", "internal"):
        size = m[key]
        if not isinstance(size, list) or len(size) != 2 or not all(type(i) is int and i > 0 for i in size):
            raise ValueError("Invalid " + key)
    if not isinstance(m["quality"], dict) or any(not number(v) for v in m["quality"].values()):
        raise ValueError("Expected actual quality groups")
    for key in ("dynamic_resolution", "frame_generation", "vsync"):
        if type(m[key]) is not bool:
            raise ValueError("Expected boolean for " + key)
    for key in ("seed", "recipe", "trim"):
        if type(m[key]) is not int or (key != "seed" and m[key] < 0):
            raise ValueError("Invalid " + key)
    for key in ("cap_hz", "target_hz", "trace_overhead_ms", "warmup_s", "radius_m", "relief_m"):
        if not number(m[key]) or (key in ("target_hz", "radius_m", "relief_m") and not m[key]):
            raise ValueError("Invalid " + key)
    if not isinstance(m["boundaries"], list) or not all(number(x) for x in m["boundaries"]):
        raise ValueError("Invalid boundaries")
    if not m["captured_utc"].endswith("Z"):
        raise ValueError("Use UTC timestamps")
    return datetime.fromisoformat(m["captured_utc"])


def compare(paths):
    if len(paths) < 6 or len(paths) % 2:
        raise ValueError("Supply at least three alternating baseline/candidate pairs")
    revisions, results, seen = [], [], set()
    seen_ids = set()
    previous = None
    for i, path in enumerate(paths):
        if path.stat().st_size > 65536:
            raise ValueError("Oversized manifest")
        run = json.loads(path.read_text(encoding="utf-8-sig"))
        stamp = validate(run)
        if previous is not None and stamp <= previous:
            raise ValueError("Captures must be chronological")
        previous = stamp
        if i < 2:
            revisions.append(run["sha"])
        if run["sha"] != revisions[i % 2] or len(revisions) != len(set(revisions)):
            raise ValueError("Expected alternating distinct revisions")
        if not i:
            baseline = run
        mismatched = [k for k in CONTROLS if run[k] != baseline[k]]
        if mismatched:
            raise ValueError("Different controls " + ", ".join(mismatched))
        profile = path.parent / run["csv"]
        long_run = run["route"] == "B15"
        if profile.stat().st_size > (2 << 30 if long_run else 32 << 20):
            raise ValueError("Capture exceeds byte limit")
        with profile.open("rb") as stream:
            digest = hashlib.file_digest(stream, "sha256").digest()
        if digest in seen:
            raise ValueError("Repeated CSV")
        seen.add(digest)
        options = dict(trim=run["trim"], target=run["target_hz"], boundaries=run["boundaries"], long_run=long_run)
        if run["mode"] == "paired_pie":
            if not run.get("pair_log"):
                raise ValueError("PairAudit needs a matching pair_log")
            data = check(path.parent / run["pair_log"], profile, seen_ids=seen_ids, **options)
            if i and scene != data["paired_pie"]:
                raise ValueError("Different observed paired scenes")
            scene = data["paired_pie"]
        else:
            data = audit(profile, **options)
        if ("PairAudit" in data["flags"]) != (run["mode"] == "paired_pie"):
            raise ValueError("Pair mode disagrees with capture")
        if "QualityTest" in data["flags"] or (i and flags != data["flags"]):
            raise ValueError("Unstable route switches")
        flags = data["flags"]
        if run["route"] == "B15" and data["pacing"]["elapsed_s"] < 1800:
            raise ValueError("Incomplete sustained run")
        results.append(data["pacing"])

    summary = {}
    for metric in ("mean_ms", "median", "p95", "p99", "maximum"):
        a = [r[metric] for r in results[::2]]
        b = [r[metric] for r in results[1::2]]
        saving = median(a) - median(b)
        summary[metric] = dict(baseline_ms=a, candidate_ms=b, median_saved_ms=saving,
                               percent_saved=100 * saving / median(a),
                               ranges_overlap=max(min(a), min(b)) <= min(max(a), max(b)))
    return dict(schema=SCHEMA, route=baseline["route"], mode=baseline["mode"], revisions=revisions,
                observed=summary, pacing=results,
                caution="Overlapping ranges are inconclusive. Verify drift and visual evidence independently.")

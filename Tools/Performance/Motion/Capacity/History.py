"""Reported rain peaks only. Unreported frames and actor identities are unknown.

One maximum per closed file, even for interleaved PIE worlds. Screenshot
runs contribute demand observations only. No timing or pooled statistics.
"""
import argparse
from collections import Counter
import json
from pathlib import Path
import re

NAME = re.compile(r"0(?:2[4-9]|3[0-7])-.+\.log", re.I)
FOLLOW_UP = re.compile(r"0(?:3[89]|40)-.+\.log", re.I)
LIMIT = 1 << 20
MARK = "GENESIS_RAIN_COST "
ROW = re.compile(
    r"view=\S+ frames=[1-9]\d{0,8} peak_quads=(\d{1,5}) capacity=(\d{1,5})"
    r" mean_ms=\d+\.\d+ peak_ms=\d+\.\d+ submit_mean_ms=\d+\.\d+ submit_peak_ms=\d+\.\d+"
    r"(?: ground=\d+ character=\d+)?")
ROUTES = {"-pairaudit": "PAIR", "-faceroute": "FACE", "-stormwalk": "WADE",
          "-rainwalk": "RAIN_WALK", "-creekreview": "RILL", "-swashreview": "RECESS"}
FAULT = re.compile(
    r": (?:Error|Fatal):|Fatal error|Assertion failed|Ensure condition failed|Traceback \(most recent|"
    r"GPU crashed|video memory has been exhausted|marking job queue overflow|"
    r"Failed to compile Material|Default Material will be used|missing usage flag Nanite", re.I)
SHOT = re.compile(r"(?i)-\w*shots?\b|Tracing Screenshot|LogScreenshot:|Screenshot (?:saved|taken)|"
                  r"Cmd: (?:HighRes)?Shot\b|Cmd: (?:Take|HighRes|Bug)?Screenshot\b")
FAILED = re.compile(r"GENESIS_\w+ (?:FAIL|DEFER|YIELD)\b")


def inspect_log(text):
    """Return only sanitized rejection labels, shot status and reported peak."""
    reasons = set()
    if (text.count("LogExit: Exiting.") != 1 or text.count("Log file closed,") != 1 or
            not re.search(r"LogExit: Exiting\.\s*\n[^\n]*Log file closed, [^\n]+\s*\Z", text)):
        reasons.add("unclean_exit")
    commands = re.findall(r"LogInit: Command Line: (.*)", text)
    switches = set(commands[0].lower().split()) if len(commands) == 1 else set()
    if any(token.split("=", 1)[0].strip('"') == "-rainsmallmesh" for token in switches):
        reasons.add("small_mesh")
    if FAULT.search(text):
        reasons.add("fault")
    expected = [route for flag, route in ROUTES.items() if flag in switches]
    if FAILED.search(text):
        reasons.add("failed_or_yielded")
    elif (not switches.intersection({"-rainaudit", "-rainroute"}) or len(expected) != 1 or
          len(re.findall(rf"GENESIS_{expected[0]} PASS\b", text)) != 1):
        reasons.add("missing_or_ambiguous_route")

    peak = None
    for line in text.splitlines():
        if MARK.rstrip() not in line:
            continue
        match = ROW.fullmatch(line.partition(MARK)[2].rstrip())
        if not match:
            reasons.add("malformed_report")
            continue
        value, capacity = map(int, match.groups())
        if value > capacity or not 0 < capacity <= 7648:
            reasons.add("malformed_report")
        if capacity != 2048:
            reasons.add("other_capacity")
        peak = max(value, peak or 0)
    if peak is None:
        reasons.add("malformed_report")
    return reasons, bool(SHOT.search(text)), peak


def group(peaks):
    return {"logs": len(peaks), "peak_quads": max(peaks, default=None),
            "above_1535": sum(p > 1535 for p in peaks)}


def scan(directory, follow_up=False):
    counts = Counter(matched=0, skipped_size_or_type=0, no_reports=0, with_reports=0, excluded=0)
    excluded = Counter()
    shots, ordinary = [], []
    paths = []
    pattern = FOLLOW_UP if follow_up else NAME
    for path in Path(directory).iterdir():
        if pattern.fullmatch(path.name):
            if len(paths) == 300:
                raise ValueError("Too many numbered logs")
            paths.append(path)
    counts["matched"] = len(paths)
    for path in paths:
        if path.is_symlink() or not path.is_file() or path.stat().st_size >= LIMIT:
            counts["skipped_size_or_type"] += 1
            continue
        with path.open("rb") as stream:
            data = stream.read(LIMIT)
        if len(data) == LIMIT:
            counts["skipped_size_or_type"] += 1
            continue
        if b"GENESIS_RAIN_COST" not in data:
            counts["no_reports"] += 1
            continue
        counts["with_reports"] += 1
        reasons, shot, peak = inspect_log(data.decode("utf-8-sig", errors="replace"))
        if reasons:
            counts["excluded"] += 1
            excluded.update(reasons)
        else:
            (shots if shot else ordinary).append(peak)
    return dict(files=dict(counts), exclusion_counts_overlap=dict(excluded),
                eligible=group(ordinary + shots), screenshots=group(shots),
                no_screenshot_marker=group(ordinary))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--follow-up", action="store_true", help="Use only 038–040 instead of 024–037")
    args = parser.parse_args()
    try:
        print(json.dumps(scan(args.directory, args.follow_up), sort_keys=True, indent=2))
    except (OSError, ValueError):
        parser.error("Cannot read bounded archive of 300 numbered logs or fewer")

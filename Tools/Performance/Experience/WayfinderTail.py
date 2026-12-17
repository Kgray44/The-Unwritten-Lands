"""Audit the two logged Wayfinder engine windows without inferring presentation."""
import argparse
from datetime import datetime
import json
import math
from pathlib import Path
import re


WINDOW = re.compile(r"GENESIS_FRAME_WINDOW phase=(before_menu|stop) frames=(\d{1,3}) "
                    r"mean_fps=(\d{1,10}\.\d{3}) low_fps=(\d{1,10}\.\d{3}) tail=([1-6]) photo=([01])")
FRAME = re.compile(r"GENESIS_SLOW_FRAME phase=(before_menu|stop) id=([1-9]\d{0,19}) "
                   r"ms=(\d{1,8}\.\d{4}) menu=([01]) photo=([01])")
PREFIX = r"(?:\[\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3}\]\[ *\d{1,3}\])?"
TAGS = re.compile("^"+PREFIX+r"LogTemp: Display: (GENESIS_(?:FRAME_WINDOW|SLOW_FRAME)[^\r\n]*)\r?$", re.M)
CLOSED = re.compile("^"+PREFIX+r"Log file closed, [^\r\n]{1,64}\s*\Z", re.M)
MAX_BYTES = 32 << 20
MS_ERROR = .000050001
HZ_ERROR = .000500001


def require(ok):
    if not ok:
        raise ValueError("Invalid or ambiguous Wayfinder tail evidence")


def window(header, frames):
    phase, n, mean, low, count, photo = header.groups()
    n, count, mean, low, photo = int(n), int(count), float(mean), float(low), bool(int(photo))
    require(1 <= n <= 512 and len(frames) == count == (n+99)//100)
    require(0 < low <= mean <= 1e9)
    items = []
    for match in frames:
        require(match and match[1] == phase)
        key, ms, menu, shot = int(match[2]), float(match[3]), bool(int(match[4])), bool(int(match[5]))
        require(0 < ms <= 86400000 and key < 2**64 and (n == 512 or key <= n))
        require(not shot or photo)
        require(not items or items[-1]["ms"] >= ms)
        # Equal printed milliseconds can hide a difference before rounding.
        items.append(dict(id=key, ms=ms, menu=menu, photograph=shot))
    ids = {v["id"] for v in items}
    require(len(ids) == count and max(ids)-min(ids) < n)
    total = math.fsum(v["ms"] for v in items)
    # Both the FPS label and the logged intervals are rounded. Test interval
    # overlap instead of forcing equality against a second rounded result.
    minimum = total-count*MS_ERROR
    maximum = total+count*MS_ERROR
    require(1000*count/(low+HZ_ERROR) <= maximum and 1000*count/(low-HZ_ERROR) >= minimum)
    require(1000*n/(mean-HZ_ERROR) >= minimum+(n-count)*.000001)
    require(1000*n/(mean+HZ_ERROR) <= maximum+(n-count)*(items[-1]["ms"]+MS_ERROR))
    rank = n//100
    return dict(phase=phase, retained=n, mean_engine_hz=mean, low_engine_hz=low,
                from_printed_tail_hz=1000*count/total, tail_sum_ms=total,
                worst_ms=items[0]["ms"], worst_share_of_tail=items[0]["ms"]/total,
                p99_ms=items[rank]["ms"] if rank < count else None,
                session_photograph=photo, slowest=items)


def transition(before, stop, previous, current):
    """Bound retained overlap even when full windows hide the total accepted count."""
    n, m = before["retained"], stop["retained"]
    require(n <= m and (not before["session_photograph"] or stop["session_photograph"]))
    require(all(previous[k] == current[k] for k in previous.keys() & current.keys()))
    require(max(previous)-min(current) < m)
    # Any previous ID at or above the oldest reported stop ID must still be
    # retained. In a short window all earlier IDs are guaranteed to remain.
    for k in previous.keys()-current.keys():
        if m < 512 or k >= min(current):
            require(previous[k]["ms"] <= stop["slowest"][-1]["ms"])
    for k in current.keys()-previous.keys():
        if k <= max(n, max(previous)):
            require(current[k]["ms"] <= before["slowest"][-1]["ms"])
    if m == 512:
        return
    if n == m:
        require(previous == current and before["mean_engine_hz"] == stop["mean_engine_hz"])
    added = [f["ms"] for k, f in current.items() if k > n]
    unknown = m-n-len(added)
    low = math.fsum(added)-len(added)*MS_ERROR+unknown*.000001
    high = math.fsum(added)+len(added)*MS_ERROR+unknown*(stop["slowest"][-1]["ms"]+MS_ERROR)
    first, last = before["mean_engine_hz"], stop["mean_engine_hz"]
    require(1000*m/(last-HZ_ERROR)-1000*n/(first+HZ_ERROR) >= low)
    require(1000*m/(last+HZ_ERROR)-1000*n/(first-HZ_ERROR) <= high)


def parse(text):
    """One stopped session. Reject concatenated, partial or malformed records."""
    require(len(text) <= MAX_BYTES and not re.search(
        r"GENESIS_REVIEW YIELD|WAYFINDER FAIL|Ensure condition failed|Fatal error|Assertion failed|"
        r"marking job queue overflow|out of video memory|: Error:", text, re.I))
    records = []
    for m in TAGS.finditer(text):
        require(len(records) < 14 and m.end()-m.start() < 256)
        records.append(m)
    closed = CLOSED.search(text)
    require(records and len(records) == text.count("GENESIS_FRAME_WINDOW")+text.count("GENESIS_SLOW_FRAME"))
    require(closed and text.count("Log file closed,") == 1 and records[-1].end() < closed.start())
    parsed = {}
    while records:
        header = WINDOW.fullmatch(records.pop(0)[1])
        require(header and header[1] not in parsed and "stop" not in parsed)
        k = int(header[5])
        parsed[header[1]] = window(header, [FRAME.fullmatch(row[1]) for row in records[:k]])
        del records[:k]
    require("stop" in parsed)
    before = parsed.get("before_menu")
    stop = parsed["stop"]
    delta = None
    if before:
        previous = {x["id"]: x for x in before["slowest"]}
        current = {x["id"]: x for x in stop["slowest"]}
        transition(before, stop, previous, current)
        # A full ring may have wrapped. An ID found only in the final tail
        # need not be an interval that occurred after opening the menu.
        delta = dict(stop_minus_before_low_hz=stop["low_engine_hz"]-before["low_engine_hz"],
                     common_tail_ids=sorted(previous.keys() & current.keys()),
                     only_in_stop_tail=sorted(current.keys()-previous.keys()))
    return dict(clock="engine end frame", presented_hz=None, before_menu=before, stop=stop,
                comparison=delta, photograph_in_session=stop["session_photograph"])


STEP = re.compile(r"\[\s*(\d{1,3})\]LogTemp: Display: WAYFINDER step=(\d{1,2}) "
                  r"page=(-?\d+) focus=(-?\d+) keyboard=([01]) cursor=([01]) pause=([01])")
SHOT = re.compile(r'\[\s*(\d{1,3})\]LogCore: Display: Tracing Screenshot "([A-Za-z0-9]+)" '
                  r'taken with size: 1536 x 864(?=\r?$)', re.M)
STILLS = {1: "Tools", 3: "Meter", 5: "Live", 7: "Graph", 9: "Quiet", 10: "ScreenShot",
          13: "Report", 15: "Stopped", 17: "Cleared", 19: "Counter"}


def meter(text, result):
    """Inspect the isolated screenshot review. Frame labels can wrap at 1000."""
    commands = re.findall(r"LogInit: Command Line: ([^\r\n]*)", text)
    require(len(commands) == 1 and result["before_menu"] and result["photograph_in_session"])
    flags = commands[0].split()
    require(all(flags.count(k) == 1 for k in ("-game", "-unattended", "-RenderOffscreen",
                "-WayfinderReview", "-WayfinderMeter", "-VerifyFPS", "-WaymarkTest",
                "-SaveToUserDir", "-ResX=1536", "-ResY=864")))
    require(not any(x.lower().startswith(("-wayfinderprofile", "-verifyboots", "-csvprofile",
                                          "-wayfindercreek")) for x in flags))
    steps = list(STEP.finditer(text))
    require(len(steps) == text.count("WAYFINDER step=") == 21)
    require([int(s[2]) for s in steps] == list(range(21)))
    for i, s in enumerate(steps):
        closed = 7 <= i <= 11 or i >= 19
        require((s[3] == "-1") == closed and (s[4] == "-1") == closed)
        require(s[5] == s[6] == ("0" if closed else "1"))
        require(s[7] == ("1" if 12 <= i <= 18 else "0"))
    require(steps[12].end() < text.index("GENESIS_FRAME_WINDOW") <
            text.rindex("GENESIS_SLOW_FRAME") < steps[13].start())
    end = "WAYFINDER PASS performance controls"
    require(text.count(end) == 1 and steps[-1].end() < text.index(end) <
            text.find("LogExit: Exiting.") < text.index("Log file closed,"))
    shots = list(SHOT.finditer(text))
    require(len(shots) == len(STILLS) == text.count("Tracing Screenshot"))
    counter = list(re.finditer(r"WAYFINDER counter without capture ([1-9]\d{0,5}) FPS", text))
    require(len(counter) == 1 and steps[19].end() < counter[0].start() < shots[-1].start())
    require(text.count("WAYFINDER live ") == 1 and
            steps[5].end() < text.index("WAYFINDER live ") < shots[2].start())
    alignment = {}
    for shot, (i, name) in zip(shots, STILLS.items()):
        require(steps[i].end() < shot.start() < steps[i+1].start())
        require(re.fullmatch(r"ScreenShot\d+", shot[2]) if i == 10 else shot[2] == name)
        if 4 < i < 12:
            alignment[name] = (int(shot[1])-int(steps[4][1])) % 1000
    for phase in ("before_menu", "stop"):
        for frame in result[phase]["slowest"]:
            frame["shot_offset_candidates"] = [k for k, v in alignment.items() if frame["id"] % 1000 == v]
    return dict(review_only=True, screenshots=len(shots), counter_after_stop=int(counter[0][1]),
                offsets_mod_1000=alignment, exact_identity=False)


def walk(text, result):
    """Validate the 069 screenshot-free recording and its later review still."""
    require(result["before_menu"] and not result["photograph_in_session"])
    require(all(result[phase]["retained"] == 512 for phase in ("before_menu", "stop")))
    commands = re.findall(r"LogInit: Command Line: ([^\r\n]*)", text)
    require(len(commands) == 1)
    require(re.fullmatch(
        r"/Game/UnwrittenLands/Worlds/Maps/L_Windward -game -unattended -RenderOffscreen "
        r"-windowed -ResX=1536 -ResY=864 -nosplash -NoSound -NoLiveCoding -NoP4 -NoRestoreOpenAssets "
        r"-NoSourceControl -NoAutoRecompile -ModelContextProtocolPort=\d{1,5} -NoThrottling "
        r"-WayfinderReview -WayfinderMeter -WalkTiming -WaymarkTest -SaveToUserDir "
        r"-UserDir=\S+ -abslog=\S+", commands[0]))
    steps = list(STEP.finditer(text))
    require(len(steps) == text.count("WAYFINDER step=") == 6)
    times = []
    controls = [(0,0,1,0), (27,0,1,0), (-1,-1,0,0), (0,0,1,1), (27,8,1,1), (27,8,1,1)]
    for i, (s, (page, focus, active, paused)) in enumerate(zip(steps, controls)):
        require(tuple(map(int, s.groups()[1:])) == (i, page, focus, active, active, paused))
        begin = text.rfind("\n", 0, s.start())+1
        times.append(datetime.strptime(text[begin:s.start()], "[%Y.%m.%d-%H.%M.%S:%f]"))
    require(all(a < b for a, b in zip(times, times[1:])))
    hold = (times[2]-times[1]).total_seconds()
    require(9.99 <= hold < 11.)
    require(text.count("EMBODY_HAIR") == 1 and text.count("GENESIS_OUTFIT") == 1)
    require(0 <= text.find("EMBODY_HAIR bound mesh=SM_WrenFace finish=M_ChestnutFace guides=336") <
            text.find("GENESIS_OUTFIT Wren Ridge Welt role=3") < steps[0].start())
    moved = list(re.finditer(r"WAYFINDER walk cm=(\d{1,7}\.\d)(?=\r?$)", text, re.M))
    require(len(moved) == 1 and float(moved[0][1]) >= 500)
    require(steps[2].end() < moved[0].start() < steps[3].start() <
            text.index("GENESIS_FRAME_WINDOW") < text.rindex("GENESIS_SLOW_FRAME") < steps[4].start())
    shots = list(SHOT.finditer(text))
    require(len(shots) == text.count("Tracing Screenshot") == 1 and shots[0][2] == "Walk")
    require(not re.search(r"LogScreenshot:|Screenshot (?:saved|taken)|Capture started\. CSV ID:|"
                          r"WAYFINDER (?:live|counter|profile=)", text, re.I))
    require(text.count("WAYFINDER PASS") == 1 and steps[4].end() < shots[0].start() <
            steps[5].start() < text.find("WAYFINDER PASS timed walk") <
            text.find("LogExit: Exiting.") < text.index("Log file closed,"))
    return dict(walk_cm=float(moved[0][1]), step_span_s=hold, review_stills_after_stop=1,
                start_to_press_s=(times[1]-times[0]).total_seconds(),
                release_to_stop_s=(times[3]-times[2]).total_seconds(),
                retained_seconds_approx={k: 512/result[k]["mean_engine_hz"] for k in ("before_menu", "stop")},
                overlay_enabled=None)


def check(path, *, review=False, timed_walk=False):
    require(not (review and timed_walk))
    with path.open("rb") as stream:
        data = stream.read(MAX_BYTES+1)
    require(len(data) <= MAX_BYTES)
    text = data.decode("utf-8-sig", errors="replace")
    result = parse(text)
    result["screenshot_diagnostics"] = "Tracing Screenshot" in text or "LogScreenshot:" in text
    if review:
        result["meter"] = meter(text, result)
    if timed_walk:
        result["walk"] = walk(text, result)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--meter-review", action="store_true", help="Check the isolated 069 visual review")
    modes.add_argument("--timed-walk", action="store_true", help="Check screenshot isolation and the paired windows")
    args = parser.parse_args()
    try:
        print(json.dumps(check(args.log, review=args.meter_review, timed_walk=args.timed_walk),
                         allow_nan=False, indent=2))
    except (OSError, ValueError, OverflowError):
        parser.error("Expected one closed Wayfinder log with a complete stopped frame report")

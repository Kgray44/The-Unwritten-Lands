"""Independent, read-only B06 timing evidence for CreekReview's three wading steps."""
import argparse
import csv
import json
import math
from pathlib import Path
import re

from . import Capture

FLAGS = ("-unattended -nosound -nothrottling -meadowaudit -facecontrols -waymarktest "
         "-creekreview -wakereview -sortedbed -wadetest -coastaudio -grovetest "
         "-rainaudit -wakeprofile -csvgpustats -csvcategories=gpumem").split()
BLOCK = re.compile(r"-stepreview|-comparejet|-(?:\w*trial|wakeside|bankreview|bedfingerprint|outletreview|pairaudit|"
                   r"shorewalk|frameaudit|faceaudit|renderoffscreen|nullrhi|game)\b", re.I)
BAD = re.compile(
    r"GENESIS_\w+ (?:FAIL|DEFER|YIELD)|: (?:Error|Fatal):|Fatal error|Ensure condition failed|"
    r"Assertion failed|Traceback \(most recent|GPU crashed|video memory has been exhausted|"
    r"marking job queue overflow|missing usage flag Nanite|Default Material will be used|"
    r"Failed to compile Material|LogScreenshot:|Tracing Screenshot|Screenshot (?:saved|taken)|"
    r"Cmd: (?:HighRes)?Shot\b|Cmd: (?:Take|Bug|HighRes)?Screenshot\b", re.I)
NUMBER = r"(-?\d{1,8}(?:\.\d{1,9})?)"
WATER = (r" depth=" + NUMBER + r" velocity=<Struct 'Vector' \(0x[0-9a-fA-F]+\) "
         r"\{x: " + NUMBER + ", y: " + NUMBER + ", z: " + NUMBER + r"\}>")
CASES = ("down", "up", "return")
STOP = "CsvProfile STOP"


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def validate_command(command):
    switches = command.lower().strip('"').split()
    require(all(switches.count(f) == 1 for f in FLAGS) and
            command.lower().count("-execcmds=") == 1 and
            '-execcmds="py creekreview.py"' in command.lower() and
            not (Capture.SHOT.search(command) or BLOCK.search(command)), "Unexpected Wake command")


def evidence(log):
    require(log.stat().st_size <= 64 << 20, "Log too large")
    text = log.read_text(encoding="utf-8-sig", errors="replace")
    Capture.exclude_staging(text)
    require(not BAD.search(text), "Fault, screenshot or yield")
    # Fail on unexpected, duplicated or reordered route lines. Ignore unrelated engine chatter.
    keys = re.compile(r"LogInit: Command Line: |LogWorld: Bringing World |GENESIS_(?:RILL|WAKE|BED|"
                      r"FOOTFALL|RING)\b|Capture started\. CSV ID:|CSVEvent \"Cmd: (?:Input\.|CsvProfile)|"
                      r"Capture Ended\. Writing CSV|LogCsvProfiler: Display:\s+Frames :|"
                      r"LogExit: Exiting\.|Log file closed,")
    selected = (line[m.start():] for line in text.splitlines() if (m := keys.search(line)))

    def take(pattern):
        matched = re.fullmatch(pattern, next(selected, ""))
        require(matched, "Missing, repeated or out-of-order Wake evidence")
        return matched.groups()

    validate_command(take(r"LogInit: Command Line: (.*)")[0])
    take(r"LogWorld: Bringing World .*/UEDPIE_0_L_Windward\.L_Windward up for play .*")
    take(r"GENESIS_RILL recipe \(1166, 512\.0, 84\.0, 3\)")
    reverse, low, high = map(int, take(r"GENESIS_RILL reverse=(\d+) width_cm=(\d+)\.\.(\d+)"))
    require(reverse > 10 and low > 0 and high-low > 60, "Invalid creek")
    take(r"GENESIS_BED digest=[0-9a-f]{64}")
    flow = float(take("GENESIS_WAKE return_cm_s=" + NUMBER)[0])
    require(flow < 0, "No reverse flow")
    identifier, = take(r"Capture started\. CSV ID: ([a-fA-F0-9]{32})")
    require(re.findall(r'Metadata set : csvid="([^"]*)"', text) == [identifier] and
            re.findall(r'Metadata set : csvmaxfilebytesreached="([^"]*)"', text) == ["0"],
            "Inconsistent capture metadata")
    events = []
    phases = []

    def event(cmd):
        index = int(take('CSVEvent "Cmd: ' + re.escape(cmd) + r'" \[Frame (\d+)\]')[0])
        events.append((index, cmd))
        return index

    for name in CASES:
        label = "GENESIS_WAKE case=" + name
        depth, x, y, z = map(float, take(label + WATER))
        # Fixed 1166 crossing. Down/up sample the same current, the eddy flows back.
        require(0 < depth < 65 and (x < 0 if name == "return" else x > 0), "Invalid water sample")
        start = event("Input.+key W")
        count, speed = take(r"GENESIS_FOOTFALL emitted=(\d+) speed=" + NUMBER)
        ring_x, ring = map(float, take("GENESIS_RING x_cm=" + NUMBER + " depth_cm=" + NUMBER))
        # Spindrift caps the burst at 38 * clamp(0.002 * speed, 0.45, 1.38)
        # and can emit fewer particles under pressure. The speed log rounds to 0.1 cm/s.
        limit = int(38 * min(1.38, max(.45, (float(speed)+.05)*.002)))
        require(0 < int(count) <= limit and float(speed) >= 30 and 0 < ring < 65 and
                abs(ring_x) <= 51200, "Invalid footfall")
        end = event("Input.-key W")
        samples = []
        for i, threshold in enumerate((.23, .39, .59, .86)):
            t = float(take(label + f" sample={i} step_s=" + NUMBER)[0])
            require(threshold <= t <= threshold+.15 and (not samples or t > samples[-1]),
                    "Observation missed")
            samples.append(t)
        phases.append(dict(case=name, depth_cm=depth, velocity_cm_s=[x, y, z], emitted=int(count),
                           speed_cm_s=float(speed), ring_x_cm=ring_x, ring_depth_cm=ring, observations_s=samples,
                           press_raw=start, release_raw=end))
    event(STOP)
    take(r"Capture Ended\. Writing CSV to file : .+")
    frames = int(take(r"LogCsvProfiler: Display:\s+Frames : (\d+)")[0])
    take("GENESIS_WAKE PASS timing route")
    take(r"LogExit: Exiting\.")
    close, = take(r"(Log file closed, .+)")
    require(not next(selected, "") and text.rstrip().endswith(close), "Data after closure")
    return identifier, events, frames, dict(phases=phases, return_cm_s=flow, warnings=text.count(": Warning:"))


def check(log, profile):
    identifier, expected, frames, scene = evidence(Path(log))
    profile = Path(profile)
    header, rows, _ = Capture.read_csv(profile, expected_id=identifier)
    require(len(rows) == frames and frames == expected[-1][0]+1, "Wrong capture length")
    with profile.open(encoding="utf-8-sig") as stream:
        trailer, = [line for line in stream if line.startswith("[HasHeaderRowAtEnd]")]
    require(trailer.lower().count("[commandline],") == 1 and
            "[csvmaxfilebytesreached],0," in trailer.lower(), "Missing CSV metadata")
    validate_command(trailer.lower().split("[commandline],")[1].strip())
    events, times, dt = [], [], []
    column = header.index("FrameTime")
    for index, row in enumerate(rows):
        require(len(row) > column, "Short CSV row")
        interval = float(row[column])
        require(math.isfinite(interval) and interval > 0, "Invalid interval")
        dt.append(interval)
        for item in row[0].split(";"):
            if not re.search(r"Input\.|CsvProfile", item, re.I):
                continue
            match = re.fullmatch(r"Cmd: (Input\.[+-]key W|CsvProfile STOP)##" + NUMBER, item)
            require(match, "Unexpected CSV input")
            events.append((index, match[1]))
            times.append(float(match[2]))
    require(events == expected and 1.9 <= times[0] <= 2.5 and
            abs(math.fsum(dt[1:events[0][0]+1])/1000 - times[0]) <= .1,
            "Log and profile events differ")
    # UE's first FrameTime can include pre-capture work. Align differences, never absolute clocks.
    for i, (index, _) in enumerate(events[1:], 1):
        previous = events[i-1][0]
        distance = times[i]-times[i-1]
        require(index > previous and distance > 0 and
                abs(math.fsum(dt[previous:index])/1000-distance) <= .05, "Event clock disagreement")
    for i, phase in enumerate(scene["phases"]):
        press, release, following = times[i*2:i*2+3]
        require(.17 <= release-press <= min(.33, phase["observations_s"][0]) and
                (3.5 <= following-press <= 4.1 if i < 2 else 1.55 <= following-press <= 2.1),
                "Unexpected stride duration")
        start = phase["press_raw"]
        end, duration = start, 0.
        while duration < 1550 and end < events[i*2+2][0]:
            duration += dt[end]
            end += 1
        require(duration >= 1550, "Truncated step")
        phase.update(press_s=press, release_s=release, end_raw_exclusive=end,
                     window=Capture.pace(dt[start:end], 60))
    del rows
    report = Capture.audit(profile, expected_id=identifier)
    scene.update(raw_frames=frames, raw_max_ms=max(dt), raw_peak_index=dt.index(max(dt)),
                 trim_each=report["trim"], pacing=report["pacing"],
                 retained_peak_raw=report["worst"]["raw_index"],
                 counters={k: report["counters"][k] for k in ("GameThreadTime", "GPUTime",
                           "GPU/SingleLayerWater", "GPU/SingleLayerWaterDepthPrepass")})
    return scene


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("profile", type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(check(args.log, args.profile), allow_nan=False, indent=2))
    except (ValueError, OSError, csv.Error, OverflowError):
        parser.error("Unavailable, incomplete or mismatched Wake evidence")

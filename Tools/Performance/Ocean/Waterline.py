"""071 Windward Bow / Boots receipt checks. Screenshot routes, never timing."""
import argparse
import json
from pathlib import Path
import re

from Tools.Performance.Qualification import Capture
from Tools.Performance.Qualification.Wake import require

LIMIT = 8 << 20
TARGETS = (45, 65, 85, 100, 110, 130)
FLAGS = ("-unattended -NoSound -NoThrottling -MeadowAudit -FaceControls -WaymarkTest "
         "-WadeTest -GroveTest -RainAudit -CoastShots").split()
BAD = re.compile(r"GENESIS_\w+ (?:FAIL|DEFER|YIELD)|: (?:Error|Fatal):|Fatal error|Ensure condition failed|"
                 r"Assertion failed|Traceback \(most recent|GPU crashed|video memory has been exhausted|"
                 r"marking job queue overflow|Failed to compile Material|Default Material will be used|"
                 r"Capture started\. CSV ID:|CSVEvent |Capture Ended\. Writing CSV", re.I)
EVENT = re.compile(r"GENESIS_(?:WATERLINE|FOOTFALL|RING|WAKE_CONTACT|RETURN|VIEW|WADE)\b")
PREFIX = re.compile(r"^\[[\d.:-]+\]\[ *(\d{1,3})\](LogTemp: Display: |LogPython: )GENESIS_(.*)$")
F = r"(-?\d{1,8}\.\d{1,4})"
LINE = re.compile(f"WATERLINE depth_cm={F} weight={F} toe_cm={F} final_cm={F} shift_cm={F}")
FALL = re.compile(r"FOOTFALL emitted=(\d{1,3}) speed="+F+r" creek=([01]) depth_cm="+F+
                  f" current_cm_s={F}/{F} along_cm_s={F} carry_cm_s={F}/{F} gain={F}")
RING = re.compile(f"RING x_cm={F} depth_cm={F} foot=(-1|0|1) offset_cm={F}")
CONTACT = re.compile(r"WAKE_CONTACT frame=(\d{1,16}) time="+F+r" bone=ball_([lr]) source=(socket|support) delta_cm="
                     + F + rf" world=\({F},{F}\) local=\({F},{F}\)")


def immersion(depth):
    t = min(1., max(0., (depth-35.)/25.))
    return t*t*(3.-2.*t)


def eligible(depth, foot, skeleton_ok, original, candidate, above_feet):
    """Synthetic branch oracle. Neither query type nor failed attempts appear in WATERLINE."""
    return (depth > 35 and foot in (0, 1) and skeleton_ok and original in ("sea", "creek")
            and candidate == original and above_feet > 0)


def events(text):
    for line in text.splitlines():
        if EVENT.search(line):
            m = PREFIX.fullmatch(line)
            require(m and (m[2] == "LogPython: ") == m[3].startswith("WADE "), "Bad receipt prefix")
            yield int(m[1]), m[3]


def strike(take, current):
    tag, item = current
    line = None
    if item.startswith("WATERLINE"):
        depth, weight, toe, final, shift = line = tuple(map(float, take(LINE, tag)))
        # The first depth is rounded to 0.1 cm, weight to 0.001.
        require(depth >= 35 and 0 <= weight <= 1 and
                immersion(depth-.05)-.000501 <= weight <= immersion(depth+.05)+.000501, "Wrong immersion")
        require(0 <= toe <= 85 and 0 <= final <= 95 and
                abs(toe-final)-.015001 <= shift <= toe+final+.015001 and shift >= 0,
                "Impossible waterline distances")
        # Even a leg point on the opposite side of the 95 cm socket disk
        # cannot move the anchor farther than this fraction of the span.
        require(shift <= (weight+.000501)*(toe+.005+95)+.005001, "Shift exceeds blend")
    count, speed, creek, wet, *_, gain = map(float, take(FALL, tag))
    x, ring_depth, foot, offset = map(float, take(RING, tag))
    require(0 <= count <= 52 and speed >= 0 and creek == 0 and wet >= 0 and 0 <= gain <= 1.55,
            "Unexpected coastal footfall")
    require(abs(ring_depth-wet) <= .055001 and abs(x) <= 51200 and 0 <= offset <= 95,
            "Ring does not match spray")
    result = dict(emitted=int(count), x_cm=x, adjusted=bool(line), depth_cm=wet, offset_cm=offset)
    if foot < 0:
        require(not line and offset == 0, "A centre strike cannot use a limb")
        return dict(result, source="centre")
    require(speed >= 30 and (line or offset <= 85), "Unexpected unlanded strike")
    frame, stamp, bone, source, delta, *_ = take(CONTACT, tag)
    require(int(frame) % 1000 == tag and bone == "lr"[int(foot)] and float(stamp) > 0 and float(delta) >= 0,
            "Inconsistent contact frame, clock or foot")
    if line:
        require(abs(final-offset) <= .055001, "Ring missed anchor")
        result.update(centre_depth_cm=depth, weight=weight, toe_cm=toe, final_cm=final, shift_cm=shift)
    if source == "socket":
        require(abs(float(delta)-(shift if line else 0)) <= (.005051 if line else 0),
                "Socket displacement without matching adjustment")
    return dict(result, source=source, frame=int(frame), time_s=float(stamp), delta_cm=float(delta))


def route(text):
    Capture.exclude_staging(text)
    require(not BAD.search(text), "Timing, error or interrupted review")
    commands = re.findall(r"LogInit: Command Line: ([^\r\n]+)", text)
    require(len(commands) == 1, "Expected one launch")
    cmd = commands[0]
    flags = cmd.split()
    require(all(flags.count(f) == 1 for f in FLAGS) and flags.count("-WadeBoots")+flags.count("-WadeBow") == 1
            and len(re.findall(r"\s-Wade(?:Boots|Bow)", cmd, re.I)) == 1
            and cmd.count('-ExecCmds="py Wade.py"') == 1 and cmd.lower().count("-execcmds=") == 1
            and not re.search(r"-(?:StormWalk|RockProbe|OpticsTrial|CreekReview|PairAudit|WakeProfile|"
                              r"RenderOffscreen|NullRHI|Game\b|FrameAudit|FaceAudit|Hide\w*|\w*Trial)", cmd, re.I),
            "Expected isolated Bow or Boots")
    boots = "-WadeBoots" in flags
    worlds = re.findall(r"LogWorld: Bringing World (.+)", text)
    require(len(worlds) == 1 and "/UEDPIE_0_L_Windward.L_Windward up for play " in worlds[0]
            and re.findall(r"GENESIS_ISLAND digest=(\S+)", text) == ["84252641"]*2,
            "Expected 071 Windward identity")
    require(text.count("Log file closed,") == text.count("LogExit: Exiting.") == 1 and
            text.index("LogInit: Command Line:") < text.index("LogWorld: Bringing World ") <
            EVENT.search(text).start() < text.index("LogExit: Exiting.") < text.index("Log file closed,") and
            text.rfind("GENESIS_WADE") < text.index("LogExit: Exiting.") and
            "Log file closed," in text.rstrip().splitlines()[-1], "Invalid closure or order")
    return boots


def analyze(text):
    require(0 < len(text) <= LIMIT and EVENT.search(text), "Oversize or empty crossing")
    boots = route(text)
    stream = iter(events(text))
    current = next(stream, None)

    def take(pattern, tag=None):
        nonlocal current
        m = current and re.fullmatch(pattern, current[1])
        require(m and (tag is None or tag == current[0]), "Missing, reordered or mismatched receipt")
        current = next(stream, None)
        return m.groups()

    steps = []
    previous = None
    previous_index = 0
    gaps = []

    def collect():
        nonlocal previous, previous_index
        while current and current[1].startswith(("FOOTFALL", "WATERLINE")):
            require(len(steps) < 128, "Too many strikes")
            row = strike(take, current)
            if previous and "frame" in row:
                dt = round(row["time_s"]-previous["time_s"], 4)
                span = len(steps)-previous_index
                require(row["frame"] >= previous["frame"]+span and dt >= round(.17*span, 4),
                        "Noncausal strike")
                if span == 1:
                    gaps.append(dt)
            if "frame" in row:
                previous = row
                previous_index = len(steps)
            steps.append(row)

    if boots:
        pawn, = take(r"VIEW first=1 pawn=(BP_ThirdPersonCharacter_C_\d+)")
    collect()
    if boots:
        take("WADE boots entering")
    entry, feet = map(float, take(f"WADE entered x={F} feet_cm={F}"))
    require(feet <= -6 and entry > 5550, "Bad coast entry")
    collect()
    targets = []

    def collect_targets():
        while not boots and current and current[1].startswith("WADE bow "):
            require(len(targets) < len(TARGETS), "Unexpected Bow target")
            targets.append(tuple(map(float, take(f"WADE bow target={F} feet_cm={F}"))))
            collect()

    collect_targets()
    deep_x, deep_feet, old = map(float, take(f"WADE deep x={F} feet_cm={F} old_x={F}"))
    require(entry < old < deep_x and deep_feet <= -120, "Deep crossing absent")
    collect()
    collect_targets()
    if not boots:
        require(tuple(t for t, _ in targets) == TARGETS and all(-feet >= t for t, feet in targets),
                "Wrong Bow targets")
    nearby, rescued = map(float, take(f"RETURN nearby=([01]) feet_cm={F}"))
    require(rescued <= -144.85, "Premature recovery")
    if boots:
        take("VIEW first=0 pawn="+pawn)
        take("WADE boots restored")
    returned, peak, extra = map(float, take(f"WADE return x={F} peak={F} extra_cm={F}"))
    dry, dry_feet = map(float, take(f"WADE PASS dry_x={F} feet_cm={F}"))
    require(current is None and peak >= deep_x and abs(peak-old-extra) <= .015001 and
            returned <= peak-200 and 4500 < dry < peak-200 and dry_feet >= 10, "Incomplete recovery")
    adjusted = [s for s in steps if s["adjusted"]]
    require(steps and adjusted and any(s["weight"] == 1 for s in adjusted), "No full waterline evidence")
    return dict(view="Boots" if boots else "Bow", timing=None, strikes=len(steps), adjusted=len(adjusted),
                unadjusted=len(steps)-len(adjusted), full_weight_logs=sum(s["weight"] == 1 for s in adjusted),
                sources={k: sum(s["source"] == k for s in steps) for k in ("socket", "support", "centre")},
                emitted=sum(s["emitted"] for s in steps), min_observed_gap_s=min(gaps, default=None),
                max_shift_cm=max(s["shift_cm"] for s in adjusted),
                farther_from_centre=sum(s["final_cm"] > s["toe_cm"] for s in adjusted),
                nearby=bool(nearby), recovery_feet_cm=rescued, dry_feet_cm=dry_feet, steps=steps)


def check(path):
    with Path(path).open("rb") as file:
        raw = file.read(LIMIT+1)
    require(len(raw) <= LIMIT, "Log exceeded limit")
    return analyze(raw.decode("utf-8-sig", errors="replace"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--steps", action="store_true")
    args = parser.parse_args()
    report = check(args.log)
    if not args.steps:
        report.pop("steps")
    print(json.dumps(report, sort_keys=True))

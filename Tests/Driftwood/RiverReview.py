"""Ordinary solo editor-game route, one voyage in a fresh log. No engine launch.

Use -DriftwoodReceipt -ExplorerGripProbe -ExplorerRailProbe, no auto-landing.
Walk to the reported bank. Use Interact, alternate six or more pulls,
brace, reverse to that bank and use Interact again. Leave time after each
stroke for extraction. Check the actual movie as well as this log.
"""
import argparse
import math
from pathlib import Path
import re
import statistics


def need(ok, detail):
    if not ok:
        raise ValueError(detail)


def number(value):
    n = float(value)
    need(math.isfinite(n), "nonfinite reading")
    return n


def point(value):
    p = tuple(map(number, value.split(",")))
    need(len(p) == 3, "invalid vector")
    return p


def arms(log):
    # Use sequence order. UE's frame prefix wraps at 1000.
    frame = re.compile(r"\[\s*(\d+)\]LogTemp: Display: EMBODY_OAR hand=([01]) "
                       r"lower=\S+ open=\S+ bend=(\S+) centre=(\S+) elbow=(\S+)")
    hands = [[], []]
    for index, side, angle, centre, position in frame.findall(log):
        hands[int(side)].append((int(index), number(angle), number(centre), point(position)))
    need(len(hands[0]) >= 10 and [r[0] for r in hands[0]] == [r[0] for r in hands[1]],
         "need matched left and right arm samples")
    steps, second = [], []
    for h, seq in enumerate(hands):
        for i, row in enumerate(seq):
            if i < 1 or (row[0]-seq[i-1][0]) % 1000 != 1:
                continue
            steps.append((math.dist(row[3], seq[i-1][3]), row[0], h))
            if i >= 2 and (row[0]-seq[i-2][0]) % 1000 == 2:
                second.append((math.hypot(*(x-2*y+z for x,y,z in zip(
                    row[3], seq[i-1][3], seq[i-2][3]))), row[0], h))
    need(steps and second, "need contiguous arm samples")
    return dict(pairs=len(hands[0]), step_cm=max(steps), second_cm=max(second),
                bend_deg=max(r[1] for seq in hands for r in seq),
                grip_cm=max(r[2] for seq in hands for r in seq))


def review(log):
    command, = re.findall(r"LogInit: Command Line: (.+)", log)
    flags = set(command.lower().split())
    need({"-game", "-driftwoodreceipt", "-explorergripprobe", "-explorerrailprobe"} <= flags and
         not any(k in flags for k in ("-driftwood", "-driftwoodlanding", "-driftwoodoutlet",
                 "-driftwoodproof", "-waymarktest", "-nullrhi", "-nodriftwood")),
         "need an ordinary rendered walk, no proof input or teleport flags")
    need("Log file closed," in log and not re.search(
        r"Fatal error|Ensure condition failed|: Error:|DRIFT (rescue|transfer blocked|no safe launch)", log),
        "engine, transfer or rescue issue")
    events = []
    for line in log.splitlines():
        if "LogTemp: Display: DRIFT " not in line:
            continue
        fields = line.split("DRIFT ",1)[1].split()
        events.append((fields[0].split("=")[0], dict(x.split("=",1) for x in fields if "=" in x)))
    sequence = [(tag, d) for tag,d in events if tag in
                ("walk", "interact", "board", "transition", "leave")]
    need([tag for tag,d in sequence] ==
         ["walk", "interact", "board", "transition", "interact", "leave", "transition"],
         "need one walk, board and ordinary exit in order")
    setup, enter, boarded, seat, exit_key, left, shore = [d for tag,d in sequence]
    need(re.fullmatch(r"[0-9A-Fa-f]{32}", setup["id"]) and int(setup["id"],16)
         and int(setup["world"],16) and all(d["id"] == setup["id"] for tag,d in events if
         tag in ("interact", "transition", "travel")), "mixed identity")
    need(enter["role"] == "0" and enter["key"] == exit_key["key"] and
         boarded["attached"] == "1" and boarded["seat"] == "0" and
         seat["role"] == exit_key["role"] == "5" and seat["attached"] == "1" and
         seat["collision"] == seat["walk"] == left["recovery"] == "0" and
         left["remaining"] == shore["role"] == shore["attached"] == "0" and
         shore["collision"] == shore["walk"] == "1", "incorrect seat, input or exit")
    error = math.dist(point(setup["bank_cm"]), point(shore["at_cm"]))
    need(error <= 350., "landed somewhere else")
    accepted, groups, travel = [], {}, []
    aboard = False
    for tag,d in events:
        if tag == "board":
            aboard = True
        if tag == "leave":
            aboard = False
        if tag == "command" and d["accepted"] == "1":
            key = int(d["command"])
            need(key != 1, "emergency recovery")
            if 2 <= key <= 6:
                need(aboard and d["crew"] == "1", "missing occupant")
                accepted.append(key)
        if tag == "splash":
            need(aboard and d["seat"] == "0", "unoccupied splash")
            k = number(d["stroke"])
            groups.setdefault(k, []).append((int(d["side"]), d["edge"], number(d["age"])))
        if tag == "travel":
            need(aboard, "unoccupied travel")
            travel.append(d)
    need(len(groups) == len(accepted) and accepted.count(2) >= 3 and accepted.count(3) >= 3
         and 6 in accepted and (4 in accepted or 5 in accepted), "incomplete paddling sequence")
    side = 1
    for command, (start, edges) in zip(accepted, sorted(groups.items())):
        if command != 6:
            side = -1 if command in (2,4) else 1
        need([x[:2] for x in edges] == [(side,"in"), (side,"out")] and
             edges[0][2] < edges[1][2], f"missing or reversed blade event at {start}")
    need(len(travel) >= 8, "no sustained travel")
    times = [number(d["t"]) for d in travel]
    need(all(0 < b-a <= 1.0 for a,b in zip(times,times[1:])), "missing motion interval")
    depths = [number(d["draft"]) for d in travel if d["wet"]=="4"]
    need(len(depths) >= len(travel)*.7 and statistics.median(depths) > 0., "unproved immersion")
    distances = [number(d["range"]) for d in travel]
    need(max(distances) >= 6. and distances[-1] <= 3., "missing departure or return")
    need(int(travel[-1]["lap"]) > int(travel[0]["lap"]) and
         int(travel[-1]["shed"]) > int(travel[0]["shed"]), "no live waterline or wake")
    water = []
    for row in travel:
        if row["signed"] == "1":
            need(row["measured"]=="12" and setup["channel"]=="1", "invented downstream axis")
            water.append((number(row["drift"]), number(row["particle"])))
    if setup["channel"]=="1":
        need(water and max(x for x,y in water)>0., "no measured outlet transport")
    grip = re.findall(r"EMBODY_PADDLE_GRIP side=-?1 hand=[01] phase=\S+ wrist=(\d+)",log)
    bend = arms(log)
    need(len(grip)==2*bend["pairs"] and set(grip)=={"1"}, "wrist misses or missing frame")
    rail = re.findall(r"EMBODY_RAIL checked=(\d+) outside=(\d+) min_cm=(\S+) display_only=[01]",log)
    margins = [number(gap) for checked,outside,gap in rail if int(checked)>0]
    need(margins and min(margins)>0 and all(int(row[1])==0 for row in rail), "drape escaped the rail")
    return dict(rail_cm=min(margins),key=enter["key"], strokes=len(accepted), range_m=max(distances),
                shore_error_cm=round(error,2), median_draft_cm=round(statistics.median(depths)*100,2),
                signed_samples=len(water), **bend)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--arms-only", action="store_true", help="Measure an older take without certifying a route")
    options = parser.parse_args()
    data = options.log.read_text(encoding="utf-8-sig",errors="replace")
    print("Arm observations" if options.arms_only else "Route observations",
          (arms if options.arms_only else review)(data))
    print("Review continuous video at matched frame rates for arm control, dry-bank clearance and wake visibility.")

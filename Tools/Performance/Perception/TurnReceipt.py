"""Verify a closed standalone TurnSurvey log and its released UnrealLease receipt.

python -B -m Tools.Performance.Perception.TurnReceipt LOG LEASE --revision PRIMARY_SHA
Use --legacy5 only with the historical map and an explicit -TurnLegacy5 launch.
No raw log lines, process IDs, hashes, file paths or command lines are emitted.
"""
import argparse
import json
from pathlib import Path
import re
import sys

from . import TurnSurvey as T
from .Sleeve import ROW

LIMIT = 5 << 20
PIE = T.MAP.replace("L_Windward", "UEDPIE_0_L_Windward")
DIGESTS = {7: "84a44bd3", 5: "84252641"}


def require(ok):
    if not ok:
        raise ValueError("Incomplete or inconsistent TurnSurvey evidence")


def number(v):
    return type(v) in (int, float) and -1e12 < v < 1e12


def released(record, revision):
    token = T.lease_token(record, revision)
    require(record.get("outcome") == "released" and record.get("contended") is False
            and all(type(record.get(k)) is int and record[k] == 0 for k in ("code", "childCode"))
            and number(record.get("finished")) and record["started"] < record["finished"] <= record["heartbeat"])
    return token


def session(text, version):
    require(len(text) <= LIMIT and "\x00" not in text and not re.search(
        r"Traceback \(most recent|: (?:Error|Fatal):|Ensure condition failed|GENESIS_REVIEW YIELD|"
        r"GENESIS_\w+ (?:FAIL|DEFER|YIELD)|Capture started\. CSV ID:|Screenshot saved|GENESIS_PAIR ", text, re.I))
    require(text.count("\n") < 60000 and text.count("\r") < 60000)
    lines = text.splitlines()

    def one(needle):
        i, = (i for i, row in enumerate(lines) if needle in row)
        return i

    command = one("LogInit: Command Line: ")
    require(T.profile(lines[command].split("LogInit: Command Line: ", 1)[1]) == version)
    create = one("LogPlayLevel: Creating play world package:")
    world = one("LogWorld: Bringing World ")
    start = one("PIE: Play in editor total start time ")
    end = one("LogWorld: BeginTearingDown for ")
    leave = one("LogExit: Exiting.")
    close = one("Log file closed,")
    require(command < create < world < start < end < leave < close == len(lines)-1
            and all(re.search(re.escape(PIE)+r"\b", lines[i]) for i in (create, world, end)))
    # Digest is native-only in AIsland. Ignore editor preview data, if present.
    game, = (i for i in range(create, close) if "GENESIS_ISLAND " in lines[i])
    require(world < game < start and
            f"LogTemp: Display: GENESIS_ISLAND digest={DIGESTS[version]} vertices=66049 " in lines[game])
    events = []
    for i, line in enumerate(lines):
        if T.PREFIX not in line:
            continue
        require(len(line) <= 2048 and len(events) < 8)
        row = ROW.fullmatch(line)
        require(row and row[2] == "LogPython" and row[3].startswith("TURN "))
        event = row[3][5:]
        if event == "PASS":
            require(end < i < leave)
            events.append(("PASS", None))
        else:
            require(start < i < end and len(events) < 7)
            tag, payload = event.split(" ", 1)
            data = json.loads(payload, object_pairs_hook=T.unique)
            require(type(data) is dict)
            events.append((tag, data))
    require([tag for tag, _ in events] == ["START", "LEG", "LEG", "LEG", "LEG", "RESULT", "RELEASE", "PASS"])
    return [data for _, data in events[:-1]]


def parse(text, record, revision, legacy5=False):
    token = released(record, revision)
    version = 5 if legacy5 else T.RECIPE[1]
    start, *legs, result, release = session(text, version)
    initial = start["batches"]
    require(type(initial) is int and 1 <= initial <= 192)
    require(start == dict(version=version, hz=60, legs=4, ticks_per_leg=T.LEG, range_m=48,
                          batches=initial, sprint_cm_s=760, lease=token, source=T.source_token(T.__file__)))
    require(set(release) == {"ticks", "w", "shift", "sprint"} and type(release["ticks"]) is int
            and 1 <= release["ticks"] <= 6 and all(release[k] is False for k in ("w", "shift", "sprint")))
    prior, returns = 0., 0
    for i, leg in enumerate(legs, 1):
        require(set(leg) == set("leg tick x_cm distance_cm max_y_cm max_error_cm ground sprint peak_cm_s "
                                "yaw aligned fov max_gap_cm batches returns exact".split())
                and all(number(v) for v in leg.values())
                and all(type(leg[k]) is int for k in "leg tick ground sprint yaw aligned batches returns exact".split()))
        sign = 1 if i % 2 else -1
        require(leg["leg"] == i and leg["tick"] == T.LEG*i and leg["yaw"] == (0 if sign > 0 else 180)
                and 3300 <= leg["distance_cm"] <= 4900 and 700 <= leg["peak_cm_s"] <= 800
                and abs(leg["x_cm"]-(4560 if sign > 0 else 0)) <= 1250
                and abs(sign*(leg["x_cm"]-prior)-leg["distance_cm"]) <= (5.02 if i == 1 else .02)
                and 0 <= leg["max_y_cm"] <= 100 and 0 <= leg["max_error_cm"] <= 30
                and 1 <= leg["ground"] <= T.LEG and 330 <= leg["sprint"] <= T.LEG
                and T.LEG-6 <= leg["aligned"] <= T.LEG and 1 < leg["fov"] < 179
                and leg["max_gap_cm"] >= 0 and 1 <= leg["batches"] <= 192
                and returns <= leg["returns"] == leg["exact"])
        prior, returns = leg["x_cm"], leg["returns"]
    r = result
    require(set(r) == set("samples initial final peak max_plants distinct added removed replaced returns "
                          "exact changed return_plants valid_bounds unknown_bounds".split())
            and all(type(v) is int and 0 <= v <= 1_000_000_000 for v in r.values()))
    require(r["samples"] == T.TOTAL+1 and r["initial"] == initial and r["final"] == legs[-1]["batches"]
            and max(initial, *(leg["batches"] for leg in legs)) <= r["peak"] <= min(192, r["distinct"])
            and 0 < r["max_plants"] <= 256 and r["distinct"] <= 256
            and r["initial"]+r["added"] == r["final"]+r["removed"] == r["distinct"]+returns
            and 0 < returns == r["returns"] == r["exact"] <= r["removed"] and r["changed"] == 0
            and returns <= r["return_plants"] <= returns*r["max_plants"]
            and r["samples"] <= r["valid_bounds"]+r["unknown_bounds"] <= r["samples"]*r["peak"]
            and r["added"]+r["replaced"] <= r["peak"]*T.TOTAL)
    return {"version": version, "hz": 60, "legs": legs, "release_ticks": release["ticks"],
            "populated_batches": r, "visibility": None, "pre_submission_equality": None}


def read(log, lease, revision, legacy5=False):
    with lease.open("rb") as stream:
        raw = stream.read(4097)
    require(len(raw) <= 4096)
    record = json.loads(raw, object_pairs_hook=T.unique)
    with log.open("rb") as stream:
        data = stream.read(LIMIT+1)
    require(len(data) <= LIMIT)
    return parse(data.decode("utf-8-sig"), record, revision, legacy5)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("lease", type=Path)
    parser.add_argument("--revision", required=True)
    parser.add_argument("--legacy5", action="store_true")
    args = parser.parse_args()
    try:
        print(json.dumps(read(args.log, args.lease, args.revision, args.legacy5), allow_nan=False, sort_keys=True))
        return 0
    except (OSError, ValueError, KeyError, TypeError, RecursionError):
        print("Rejected TurnSurvey evidence", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())

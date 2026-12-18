"""Verify a closed standalone TurnSurvey log and its released UnrealLease receipt.

python -B -m Tools.Performance.Perception.TurnReceipt LOG LEASE --revision PRIMARY_SHA
Use --legacy5 only with the historical map and an explicit -TurnLegacy5 launch.
Add --work to --lens --track only for the native -TurnWork diagnostic.
Add --proof for placement or --demand for the pending-list replay. Exclude both from timing.
Use --lens only with the matching current-map lens diagnostic. Bounds do not prove visibility.
Add --track for a -TurnLens -TurnTrack replay. No prediction runs inside Unreal.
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


def session(text, version, lens=False, track=False, work=False, proof=False, demand=False, core=False):
    require(type(proof) is bool and (not proof or work))
    require(type(demand) is bool and (not demand or (work and not proof)))
    require(type(work) is bool and (not work or track))
    require(type(track) is bool and (not track or lens))
    require(type(lens) is bool and version in DIGESTS and not (version == 5 and lens))
    require(len(text) <= LIMIT and "\x00" not in text and not re.search(
        r"Traceback \(most recent|: (?:Error|Fatal):|Ensure condition failed|GENESIS_REVIEW YIELD|"
        r"GENESIS_\w+ (?:FAIL|DEFER|YIELD)|Capture started\. CSV ID:|Screenshot saved|GENESIS_PAIR ", text, re.I))
    require(text.count("\n") < 60000 and text.count("\r") < 60000)
    lines = text.splitlines()

    def one(needle):
        i, = (i for i, row in enumerate(lines) if needle in row)
        return i

    command = one("LogInit: Command Line: ")
    require(T.settings(lines[command].split("LogInit: Command Line: ", 1)[1]) == (version, lens, track, work, proof, demand))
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
    events, chunks, native = [], [], []
    for i, line in enumerate(lines):
        if "GENESIS_TURN_WORK" in line.upper():
            require(work and start < i < end and len(line) <= (4096 if demand else 2304) and len(native) < 320)
            row = ROW.fullmatch(line)
            require(row and row[2] == "LogTemp: Display" and row[3].startswith("TURN_WORK {"))
            data = json.loads(row[3].removeprefix("TURN_WORK "), object_pairs_hook=T.unique)
            require(type(data) is dict)
            if core:
                require(type(data.get("frame")) is int and data["frame"] % 1000 == int(row[1]))
            native.append((len(events), data))
            continue
        if "GENESIS_TURN_PATH" in line:
            require(track and start < i < end and len(line) <= 1900 and len(chunks) < 256
                    and len(events) == 6 and events[-1][0] == "RESULT")
            row = ROW.fullmatch(line)
            require(row and row[2] == "LogPython" and row[3].startswith("TURN_PATH ["))
            chunks.append(row[3].removeprefix("TURN_PATH "))
            continue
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
    require(all(("lens" in data) == (lens and tag == "RESULT") for tag, data in events[:-1]))
    require(all(("path_sha256" in data) == (track and tag == "RESULT") for tag, data in events[:-1]))
    samples = []
    if track:
        require(chunks and sum(map(len,chunks)) <= 193*1024 and all(s.isascii() for s in chunks)
                and T.path_digest(chunks) == events[5][1].pop("path_sha256"))
        for chunk in chunks:
            group = json.loads(chunk, object_pairs_hook=T.unique)
            require(type(group) is list and 0 < len(group) <= T.TOTAL+1-len(samples))
            samples.extend(group)
        require(len(samples) == T.TOTAL+1)
    require(bool(native) == work)
    return [data for _, data in events[:-1]], samples, native


def check_lens(data, r, legs):
    require(type(data) is dict and set(data) == set(
        "width height pad_cm potential outside unknown total_ns p95_ns max_ns cuts".split()))
    require(all(type(data[k]) is int and 1 <= data[k] <= 32768 for k in ("width", "height"))
            and number(data["pad_cm"]) and 43 <= data["pad_cm"] <= 150)
    n = r["samples"]
    total, p95, maximum = (data[k] for k in ("total_ns", "p95_ns", "max_ns"))
    require(all(type(t) is int and t > 0 for t in (total, p95, maximum)) and p95 <= maximum <= total <= 120_000_000_000)
    # One-based nearest rank 1369 of 1441. Include the observed maximum
    # and at least one nanosecond for every measurement below the rank.
    rank = (95*n+99)//100
    require(rank-1+(n-rank)*p95+maximum <= total <= rank*p95+(n-rank)*maximum)

    def populated(batches, plants):
        require(0 <= batches <= plants <= batches*r["max_plants"])
        return batches, plants

    def pair(value):
        require(type(value) is list and len(value) == 2 and all(type(v) is int for v in value))
        return populated(*value)

    def subtract(whole, part):
        # A residual with plants but no batches, or too few plants for its
        # remaining populated batches, is just as impossible as an overrun.
        return populated(whole[0]-part[0], whole[1]-part[1])

    potential, outside, unknown = (pair(data[k]) for k in ("potential", "outside", "unknown"))
    require(potential[0]+outside[0] == r["valid_bounds"] and unknown[0] == r["unknown_bounds"])
    cuts = data["cuts"]
    require(type(cuts) is list and len(cuts) == 3)
    fixed = r["initial"]+sum(leg["batches"] for leg in legs)
    new = lost = other = 0
    for i, cut in enumerate(cuts, 1):
        require(type(cut) is dict and set(cut) == {"tick", "live", "retained", "potential", "revealed", "arrived"})
        tick, live, retained = (cut[k] for k in ("tick", "live", "retained"))
        prior = legs[i-1]["batches"]
        require(all(type(v) is int for v in (tick, live, retained))
                and tick == i*T.LEG+1+(T.LEG-legs[i]["aligned"])
                and 1 <= live <= r["peak"] and 0 <= retained <= min(live, prior))
        now, revealed, arrived = (pair(cut[k]) for k in ("potential", "revealed", "arrived"))
        continuing = subtract(now, arrived)
        require(continuing[0] <= retained and arrived[0] <= live-retained)
        subtract(continuing, revealed)
        potential = subtract(potential, now)
        outside = subtract(outside, revealed)
        fixed += live
        new += live-retained
        lost += prior-retained
        other += live-now[0]
    # Each cut is distinct from the preceding leg endpoint. Its live
    # non-candidates cannot consume that endpoint's already revealed batches.
    remaining = n-1-len(legs)-len(cuts)
    require(fixed+remaining <= r["valid_bounds"]+r["unknown_bounds"] <= fixed+remaining*r["peak"]
            and new <= r["added"]+r["replaced"] and lost <= r["removed"]+r["replaced"]
            and other <= outside[0]+unknown[0])


def parse(text, record, revision, legacy5=False, lens=False, track=False, work=False, proof=False, demand=False):
    token = released(record, revision)
    version = 5 if legacy5 else T.RECIPE[1]
    core = record["owner"] == "core"
    events, samples, native = session(text, version, lens, track, work, proof, demand, core)
    start, *legs, result, release = events
    if proof:
        require(start.pop("proof", None) is True)
    if demand:
        require(start.pop("demand", None) is True)
    if work:
        game_s = start.pop("game_s", None)
        populations = result.pop("populations_sha256", None)
        require(number(game_s) and 2 <= game_s <= 10 and type(populations) is str
                and re.fullmatch("[0-9a-f]{64}", populations))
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
    r = result.copy()
    if lens:
        diagnostic = r.pop("lens")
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
    parsed = {"version": version, "hz": 60, "legs": legs, "release_ticks": release["ticks"],
              "populated_batches": r, "visibility": None, "pre_submission_equality": None}
    if record["owner"] == "core":
        parsed["window"] = "Core integration only. No quiet performance qualification."
        command = next(line.lower() for line in text.splitlines() if "LogInit: Command Line: " in line)
        trial = "-meadowreuse" in command
        rows = re.findall(r"LogTemp: Display: GENESIS_REUSE hits=(\d+) plants=(\d+) payload=(\d+) map=(\d+) retired=(\d+)",text)
        require(len(rows)==text.count("GENESIS_REUSE ") and bool(rows)==trial)
        if trial:
            trace = [tuple(map(int, row)) for row in rows]
            require(all(0<=a<=b<=r["returns"] and 0<=c<=d<=r["return_plants"]
                        for (a,c,*_), (b,d,*_) in zip([(0,0)]+trace,trace)))
            require(all(payload<=1536*1024 and slots<=48 for _,_,payload,_,slots in trace))
            parsed["reuse"] = dict(hits=trace[-1][0], plants=trace[-1][1],
                                   peak_payload=max(v[2] for v in trace), peak_map=max(v[3] for v in trace),
                                   peak_retired=max(v[4] for v in trace))
    if lens:
        check_lens(diagnostic, r, legs)
        parsed["lens"] = diagnostic
        if track:
            from .TurnForecast import evaluate
            parsed["forecast"] = evaluate(samples, r, legs, diagnostic["cuts"])
    if work:
        from .TurnWork import analyze
        field = "pre_submission_equality" if proof else "demand" if demand else "work"
        gaps = parsed.setdefault("extra_editor_frames", []) if core else None
        parsed[field] = analyze(native, game_s, samples, populations, r, release["ticks"], proof, demand, gaps)
    if "GENESIS_PLACEMENT" in text:
        require(proof)
        parsed["placement"] = placement(text, native, parsed.get("reuse", {}).get("hits", 0))
    return parsed


def placement(text, native, hits):
    """Partition proof-only placement including warmup. Timer overhead is included."""
    rows = re.findall(r"LogTemp: Display: GENESIS_PLACEMENT seq=(\d+) key=(\d+) candidates=(\d+) "
                      r"habitat=(\d+) fits=(\d+) seats=(\d+) fit_ns=(\d+) seat_ns=(\d+)"
                      r"(?: bed_checks=(\d+))?\r?$", text, re.M)
    arrivals = {(row["seq"], key): (count, ns, status)
                for _, row in native
                for (key, count, _, _, _, ns), (_, status) in zip(row["added"], row["proof"], strict=True)}
    require(len(rows) == text.count("GENESIS_PLACEMENT") == len(arrivals)-hits)
    total = dict(cold_tiles=len(rows), candidates=0, habitat=0, fits=0, seats=0,
                 fit_ns=0, seat_ns=0, other_ns=0, includes_warmup=True)
    with_checks = any(row[-1] for row in rows)
    if with_checks:
        total["bed_checks"] = 0
    for raw in rows:
        seq, key, candidates, habitat, fits, seats, fit_ns, seat_ns = map(int, raw[:-1])
        if with_checks:
            require(raw[-1] and int(raw[-1]) <= 2**32-1 and (seats or not int(raw[-1])))
            total["bed_checks"] += int(raw[-1])
        require((seq, key) in arrivals)
        count, ns, _ = arrivals.pop((seq, key))
        require(144 <= candidates <= 1440 and (candidates-144) % 9 == 0
                and candidates >= habitat >= fits >= seats == count
                and (fits or not fit_ns) and (seats or not seat_ns) and fit_ns+seat_ns <= ns)
        total["candidates"] += candidates
        total["habitat"] += habitat
        total["fits"] += fits
        total["seats"] += seats
        total["fit_ns"] += fit_ns
        total["seat_ns"] += seat_ns
        total["other_ns"] += ns-fit_ns-seat_ns
    require(all(count and status == 2 for count, _, status in arrivals.values()))
    return total


def read(log, lease, revision, legacy5=False, lens=False, track=False, work=False, proof=False, demand=False):
    with lease.open("rb") as stream:
        raw = stream.read(4097)
    require(len(raw) <= 4096)
    record = json.loads(raw, object_pairs_hook=T.unique)
    with log.open("rb") as stream:
        data = stream.read(LIMIT+1)
    require(len(data) <= LIMIT)
    return parse(data.decode("utf-8-sig"), record, revision, legacy5, lens, track, work, proof, demand)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("lease", type=Path)
    parser.add_argument("--revision", required=True)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--legacy5", action="store_true")
    mode.add_argument("--lens", action="store_true")
    parser.add_argument("--track", action="store_true", help="replay populated arrivals from -TurnTrack")
    parser.add_argument("--work", action="store_true", help="validate the native -TurnWork cost trial")
    extra = parser.add_mutually_exclusive_group()
    extra.add_argument("--demand", action="store_true", help="replay native -TurnDemand pending lists")
    extra.add_argument("--proof", action="store_true", help="verify ordered placement in a -TurnProof run")
    args = parser.parse_args()
    if (args.proof or args.demand) and not args.work:
        parser.error("--proof and --demand each require --work")
    if args.work and not args.track:
        parser.error("--work requires --lens --track")
    if args.track and not args.lens:
        parser.error("--track requires --lens")
    try:
        print(json.dumps(read(args.log, args.lease, args.revision, args.legacy5, args.lens, args.track,
                              args.work, args.proof, args.demand),
                         allow_nan=False, sort_keys=True))
        return 0
    except (OSError, ValueError, KeyError, TypeError, RecursionError):
        print("Rejected TurnSurvey evidence", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())

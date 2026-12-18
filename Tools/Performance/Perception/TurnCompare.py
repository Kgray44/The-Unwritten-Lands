"""Compare two released v7 sprint runs. Report observable drift only, never a speedup.

Use track, work, proof or demand as the arm name. Both files must keep their
matching source, role, immutable primary revision and distinct lease receipts.
"""
import argparse
import json
from pathlib import Path
import re
import sys

from . import TurnClock, TurnReceipt as R, TurnResidency, TurnSurvey as T
from .TurnWork import tick_at


# The labels denote the progressively enabled developer switches.
ARMS = {"track": (False,False,False), "work": (True,False,False),
        "proof": (True,True,False), "demand": (True,False,True)}
VARIABLE = {"-turnwork","-turnproof","-turndemand","-abslog","-modelcontextprotocolport"}


def require(ok):
    if not ok:
        raise ValueError("Incompatible or incomplete sprint pair")


def controls(text):
    # R.session has already verified the closed launch grammar. Ignore
    # log paths, ephemeral ports and only the switches that define an arm.
    line, = (l for l in text.splitlines() if "LogInit: Command Line: " in l)
    command = line.split("LogInit: Command Line: ",1)[1]
    options = (w.strip('"').lower() for w in re.findall(r'(?:[^"\s]|"[^"]*")+', command))
    return sorted(w for w in options if w.partition("=")[0] not in VARIABLE)


def acquire(arm, text, record, revision):
    require(arm in ARMS)
    flags = (True,True,*ARMS[arm])
    parsed = R.parse(text,record,revision,False,*flags)
    events, samples, native = R.session(text,7,*flags)
    clock = None
    if native:
        clock = TurnClock.witness(text, native, events[0]["game_s"])
        require(clock["extra_editor_frames"] == sum(parsed.get("extra_editor_frames", [])))
    options = controls(text)
    storage = set(options).intersection({"-meadowstock","-meadowreuse"})
    require(len(storage) <= 1 and (not storage or native))
    mode = next(iter(storage),"").removeprefix("-meadow") or "implicit"
    reports = None
    if mode == "reuse":
        require(record["owner"] == "core" and "reuse" in parsed)
        reports = TurnResidency.status(text, [row for _,row in native])
    else:
        require("GENESIS_REUSE" not in text.upper() and "reuse" not in parsed)
    model = None
    checks = {}
    bed = None
    details = "GENESIS_PLACEMENT" in text.upper()
    require(not details or (native and arm=="proof"))
    if native:
        require(not storage or record["owner"] == "core")
        # The original Core proof predates either cache. On the reviewed
        # new route, no meadow switch means only the local bed is enabled.
        original = revision=="88b625b52454f2186849881727170b1fb8dc7e6b"
        reviewed = storage or details or (record["owner"]=="core" and not original)
        lifetime,kind = TurnResidency.policy(revision) if reviewed else (TurnResidency.LIFETIME_US,None)
        if kind=="bed":
            bed = mode!="stock"
            if mode=="implicit":
                mode = "bed"
        require(details == (kind is not None and arm=="proof"))
        rows = [row for _,row in native]
        model = TurnResidency.study(rows,events[0]["game_s"],reports,lifetime=lifetime)
        if details:
            from . import TurnPlacement
            first = tick_at(events[0]["game_s"])
            hits = TurnResidency.replay(rows,first,lifetime=lifetime)[1] if reports else set()
            model["placement"] = TurnPlacement.partition(text,rows,first,hits,parsed.get("placement"),
                                                          bed_enabled=bed,checks=checks)
        if reports is not None:
            observed = parsed["reuse"]
            full = model["models"][1]
            require((full["measured_hits"],full["measured_plants"]) ==
                    (observed["hits"],observed["plants"]))
    return dict(arm=arm, controls=[o for o in options if o not in storage], storage=mode,
                retention=model, report=parsed, samples=samples, clock=clock, cache_reports=reports,
                local_bed=bed, bed_checks=checks,
                start=events[0].get("game_s"), digest=events[5].get("populations_sha256"),
                native=[row for _,row in native])


def path_drift(a, b):
    """All opening and measured ticks. Never align a later arrival backwards."""
    require(len(a) == len(b) == T.TOTAL+1)
    left, right = set(), set()
    mismatch = missing = extra = transition = pose = 0
    run = peak = 0
    first = first_pose = None
    for tick,(x,y) in enumerate(zip(a,b,strict=True)):
        require(x[0] == y[0] == tick)
        if x[1:3] != y[1:3] or T.yaw_error(x[3],y[3]) != 0:
            pose += 1
            if first_pose is None:
                first_pose = tick
        transition += x[4] != y[4]
        for live, values in ((left,x[4]),(right,y[4])):
            for key in values:
                if key < 0:
                    live.remove(-key)
                else:
                    live.add(key)
        if left != right:
            if first is None:
                first = tick
            mismatch += 1
            missing += len(left-right)
            extra += len(right-left)
            run += 1
            peak = max(peak,run)
        else:
            run = 0
    return dict(pose_mismatches=pose, first_pose_tick=first_pose, transition_mismatches=transition,
                different_inventory_ticks=mismatch, first_inventory_tick=first,
                longest_inventory_difference_ticks=peak, reference_only_key_ticks=missing,
                candidate_only_key_ticks=extra, same_final_inventory=left == right)


def lifetimes(samples):
    """Half-open intervals for populated keys, censored at both walk boundaries."""
    active, history = {}, {}
    for t, *_, changes in samples:
        for key in changes:
            if key < 0:
                history[-key].append((active.pop(-key),t))
            else:
                active[key] = t
                history.setdefault(key,[])
    for key,t in active.items():
        history[key].append((t,T.TOTAL+1))
    return history


def interval_drift(a,b):
    """Pair by ordinal only for equal-length histories with overlapping visits."""
    left,right = lifetimes(a),lifetimes(b)
    arrivals,departures = [],[]
    late = {}
    unpaired = opening = closing = 0
    for key in left.keys() | right.keys():
        p,q = left.get(key,[]),right.get(key,[])
        if len(p) != len(q) or any(max(x,u) >= min(y,v) for (x,y),(u,v) in zip(p,q)):
            unpaired += 1
            continue
        for (x,y),(u,v) in zip(p,q,strict=True):
            if min(x,u) == 0:
                opening += x != u
            else:
                arrivals.append(u-x)
                if u > x:
                    late[x] = max(late.get(x,0),u-x)
            if max(y,v) == T.TOTAL+1:
                closing += y != v
            else:
                departures.append(v-y)

    def observed(deltas):
        return dict(earlier=sum(v < 0 for v in deltas),same=deltas.count(0),
                    later=sum(v > 0 for v in deltas),largest_lead_ticks=-min([0]+deltas),
                    largest_delay_ticks=max([0]+deltas))

    # The first three longest delays locate replay windows for visual
    # inspection. They are not renderer-readiness or visibility evidence.
    review = sorted(late,key=lambda tick: (-late[tick],tick))[:3]
    return dict(unpaired_keys=unpaired, opening_mismatches=opening, closing_mismatches=closing,
                review_windows=[[t,t+late[t]] for t in review],
                arrivals=observed(arrivals), retirements=observed(departures))


def populations(rows):
    # TurnWork has already checked within-run counts across every visit.
    return {key:n for _,_,_,added in rows for key,n in added}


def schedule(run):
    """Compare actual stock order, including bare tiles. Do not rearrange ties."""
    first = tick_at(run["start"])
    return [(t, r["scan"], r["removed"], [entry[:2] for entry in r["added"]])
            for r in run["native"] if (t := tick_at(r["game"])-first) <= T.TOTAL]


def schedule_drift(x, y):
    """Keep order changes visible even when the same keys arrive on each tick."""
    def by_tick(rows):
        return {tick: (scan, removed, added) for tick, scan, removed, added in rows}

    def content(row):
        scan, removed, added = row
        return scan, sorted(removed), sorted(added)

    p, q = by_tick(x), by_tick(y)
    different = sorted(t for t in p.keys() | q.keys() if p.get(t) != q.get(t))
    order = [t for t in different if t in p and t in q and content(p[t]) == content(q[t])]
    measured = [t for t in different if t > 0]
    # A removal-order difference can change a bounded FIFO even if every
    # population remains identical. Keep the strict schedule verdict.
    return dict(first_difference_tick=different[0] if different else None,
                different_ticks=len(different), order_only_ticks=len(order),
                opening_difference_ticks=len(different)-len(measured),
                measured_difference_ticks=len(measured),
                first_measured_difference_tick=measured[0] if measured else None,
                measured_order_only_ticks=sum(t > 0 for t in order),
                measured_retirement_order_only_ticks=sum(
                    t > 0 and p[t][2] == q[t][2] for t in order),
                missing_update_ticks=len(p.keys()-q.keys()), extra_update_ticks=len(q.keys()-p.keys()))


def motion(legs):
    # Population at a cut is a result, not an input.
    return [{k:v for k,v in leg.items() if k not in ("batches","returns","exact")} for leg in legs]


def compare(a, b, owner):
    require(a["controls"] == b["controls"])
    flags = zip(ARMS[a["arm"]], ARMS[b["arm"]], strict=True)
    changes = sum(i != j for i,j in flags)
    storage_change = a["storage"] != b["storage"]
    mechanisms = []
    if storage_change:
        pair = {a["storage"],b["storage"]}
        require(owner=="core" and not changes and pair <= {"stock","bed","reuse"})
        if "bed" in pair:
            require(all(r.get("local_bed")==(r["storage"]!="stock") for r in (a,b)))
        if a.get("local_bed")!=b.get("local_bed"):
            mechanisms.append("root_bed")
        if "reuse" in pair:
            mechanisms.append("transform_reuse")
        changes = 1
    # Proof and demand are mutually exclusive observers of the same native
    # stream. A comparison can locate drift but cannot attribute it to either.
    require(changes <= 1 or {a["arm"], b["arm"]} == {"proof","demand"})
    ar,br = a["report"], b["report"]
    left,right = ar["lens"],br["lens"]
    require(all(left[k] == right[k] for k in ("width","height","pad_cm")))
    path = path_drift(a["samples"], b["samples"])
    same_view = (not path["pose_mismatches"] and motion(ar["legs"]) == motion(br["legs"])
                 and ar["release_ticks"] == br["release_ticks"])
    same_census = ar["populated_batches"] == br["populated_batches"]
    same_bounds = all(left[k] == right[k] for k in ("cuts","potential","outside","unknown"))
    native = drift = None
    if a["native"] and b["native"]:
        x,y = schedule(a),schedule(b)
        drift = schedule_drift(x, y)
        native = dict(same_start=tick_at(a["start"]) == tick_at(b["start"]),
                      same_opening_work=[r for r in x if r[0]<=0] == [r for r in y if r[0]<=0],
                      same_measured_work=[r for r in x if r[0]>0] == [r for r in y if r[0]>0],
                      same_key_populations=populations(x) == populations(y),
                      same_population_sequence=a["digest"] == b["digest"])
    matched = (same_view and same_census and same_bounds and not path["transition_mismatches"]
               and (native is None or all(native.values())))
    return dict(reference=a["arm"],candidate=b["arm"],integration_only=owner == "core",
                same_recorded_camera_and_movement=same_view, same_census_summary=same_census,
                same_bounds_summary=same_bounds, path=path, native=native, schedule_drift=drift,
                intervals=interval_drift(a["samples"],b["samples"]),
                changed_switches=changes, isolated_switch=changes == 1,
                changed_mechanisms=mechanisms,
                reference_clock=a["clock"], candidate_clock=b["clock"],
                reference_storage=a["storage"], candidate_storage=b["storage"],
                reference_retention=a["retention"], candidate_retention=b["retention"],
                observations_match=matched, timing_qualified=False, cross_run_transform_equality=None,
                visual_equivalence=None, saved_ms=None)


def pair(reference, candidate, revision):
    # Two successive windows with the same owner and independent child
    # processes. Either arm may run first. Never mix a Core integration
    # receipt into an optimization window.
    ra, rb = reference[2], candidate[2]
    for record in (ra,rb):
        R.released(record,revision)
    require(ra["owner"] == rb["owner"] and ra["job"] == rb["job"] and ra["child"] != rb["child"] and
            (ra["finished"] <= rb["started"] or rb["finished"] <= ra["started"]))
    return compare(acquire(*reference,revision),acquire(*candidate,revision),ra["owner"])


def read(paths):
    arm, log, receipt = paths
    with Path(receipt).open("rb") as stream:
        data = stream.read(4097)
    require(len(data) <= 4096)
    record = json.loads(data, object_pairs_hook=T.unique)
    with Path(log).open("rb") as stream:
        raw = stream.read(R.LIMIT+1)
    require(len(raw) <= R.LIMIT)
    return arm,raw.decode("utf-8-sig"),record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("reference","candidate"):
        parser.add_argument("--"+name,required=True,nargs=3,metavar=("ARM","LOG","LEASE"))
    parser.add_argument("--revision",required=True)
    args = parser.parse_args()
    try:
        result = pair(read(args.reference),read(args.candidate),args.revision)
        print(json.dumps(result,allow_nan=False,sort_keys=True))
        return 0 if result["observations_match"] else 2
    except (OSError,ValueError,KeyError,TypeError,RecursionError,AttributeError):
        print("Rejected sprint comparison",file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())

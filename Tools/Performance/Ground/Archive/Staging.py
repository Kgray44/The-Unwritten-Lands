"""Compare closed 049 BedFingerprint trials. No capture, engine calls or file writes."""
import argparse
import json
from statistics import median

from .Ground import ARMS, check, read

MEMORY = ("bytes_section", "bytes_ocean", "bytes_populate")
COST = ("scope_ms", "island_total_ms", "creek_inside_sample_ms", "sample_ms", "hash_ms", "register_ms",
        "section_ms", "soil_ms", "ground_mesh_ms", "ocean_ms")
ROLES = ("preview", "pie_solo")


def compare(verify, audits, *, scratch=None):
    """Retain both worlds separately. Exclude the hash verification run times."""
    check(len(verify) == 2 and len(audits) <= 24 and len(audits) % 2 == 0)
    all_runs = [*verify, *audits]
    check(len({(x["recipe"], x["material"]) for x in all_runs}) == 1)
    check(len({x["started"] for x in all_runs}) == len(all_runs))
    check(len({(x["bed"], x["channel"]) for x in all_runs}) == 1)
    check(all(tuple(x["roles"]) == ROLES and x["shingle_count"] == 1507 for x in all_runs))
    check(all(x["mode"] == "verify" for x in verify))
    check(scratch is None or scratch in ARMS and scratch != "control")

    def candidate(run):
        if scratch is None:
            check(run["scratch"] is None)
            return run["stage"]
        check(run["stage"] and run["scratch"] in ("control", scratch))
        return run["scratch"] == scratch

    check(not candidate(verify[0]) and candidate(verify[1]))
    check(all(x["mode"] == "audit" for x in audits))
    reference = verify[0]["roles"]["preview"]
    check(all(r == reference for x in verify for r in x["roles"].values()))
    ordered = sorted(audits, key=lambda x: x["started"])
    pairs = []
    for i in range(0, len(ordered), 2):
        first, second = ordered[i:i+2]
        check(candidate(first) != candidate(second))
        pairs.append((second, first) if candidate(first) else (first, second))

    before, after = ("control", scratch) if scratch else ("immediate", "staged")

    def summarize(role):
        def metric(key, group="roles"):
            base = [a[group][role][key] for a, _ in pairs]
            trial = [b[group][role][key] for _, b in pairs]
            differences = [round(b-a, 4) for a, b in zip(base, trial)]
            return {before: base, after: trial, after+"_minus_"+before: differences,
                    "median_change": round(median(differences), 5)}
        return dict(selected_array_bytes={k: metric(k) for k in MEMORY},
                    scratch_bytes={k: metric(k, "allocations") for k in verify[0]["allocations"].get(role, {})},
                    diagnostic_ms={k: metric(k) for k in COST},
                    state_codes=[[row["roles"][role]["body_registered"], row["roles"][role]["body_section"]]
                                 for row in ordered])

    return dict(route=f"Windward v{verify[0]['recipe']} BedFingerprint, fixed 30 Hz PIE",
                material=verify[0]["material"],
                coast_shots_flag=True, screenshot_receipts=0,
                observations=len(all_runs), warning_records=sum(r["warnings"] for r in all_runs),
                matched=["ground_section", "ocean_section", "bed", "channel"],
                control=before, candidate=after, cost_pairs=len(pairs),
                chronological_order=[after if candidate(x) else before for x in ordered],
                worlds={role: summarize(role) for role in ROLES} if pairs else {},
                peak_process_bytes=None, walkable_floor=None, speedup_verified=False)


def analyze(control, candidate, audits, *, scratch=None):
    check(len(audits) <= 24 and len(audits) % 2 == 0)
    def load(path, mode, selector=None):
        return read(path, mode=mode, bed=True, current=True, scratch=selector)
    baseline = "control" if scratch else None
    v = [load(control, "verify", baseline), load(candidate, "verify", scratch)]
    timed = [load(path, "audit", baseline if i%2 == 0 else scratch) for i, path in enumerate(audits)]
    return compare(v, timed, scratch=scratch)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("control", help="GroundVerify with GroundImmediate, or with ArrivalControl for --scratch")
    cli.add_argument("candidate", help="GroundVerify with staged ocean buffers, plus selected arm for --scratch")
    cli.add_argument("audits", nargs="*", help="Complete audit pairs in control/candidate order, sorted by map load")
    cli.add_argument("--scratch", choices=("normals", "points", "both"), help="Compare two staged 049 builds")
    try:
        print(json.dumps(analyze(**vars(cli.parse_args())), allow_nan=False, indent=2))
    except (ValueError, OSError, TypeError, KeyError, IndexError, OverflowError):
        cli.error("Incomplete, incompatible or ambiguous Windward staging evidence")

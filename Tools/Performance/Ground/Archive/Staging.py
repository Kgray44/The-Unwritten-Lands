"""Compare closed 049 BedFingerprint trials. No capture, engine calls or file writes."""
import argparse
import json
from statistics import median

from .Ground import check, read

MEMORY = ("bytes_section", "bytes_ocean", "bytes_populate")
COST = ("scope_ms", "island_total_ms", "creek_inside_sample_ms", "sample_ms", "hash_ms", "register_ms",
        "section_ms", "soil_ms", "ground_mesh_ms", "ocean_ms")
ROLES = ("preview", "pie_solo")


def compare(verify, audits):
    """Retain both worlds separately. Exclude the hash verification run times."""
    check(len(verify) == 2 and len(audits) <= 24 and len(audits) % 2 == 0)
    all_runs = [*verify, *audits]
    check(len({x["started"] for x in all_runs}) == len(all_runs))
    check(len({(x["bed"], x["channel"]) for x in all_runs}) == 1)
    check(all(tuple(x["roles"]) == ROLES and x["shingle_count"] == 1507 for x in all_runs))
    check(all(x["mode"] == "verify" for x in verify) and {x["stage"] for x in verify} == {False, True})
    check(all(x["mode"] == "audit" for x in audits))
    reference = verify[0]["roles"]["preview"]
    check(all(r == reference for x in verify for r in x["roles"].values()))
    ordered = sorted(audits, key=lambda x: x["started"])
    pairs = []
    for i in range(0, len(ordered), 2):
        first, second = ordered[i:i+2]
        check(first["stage"] != second["stage"])
        pairs.append((second, first) if first["stage"] else (first, second))

    def summarize(role):
        def metric(key):
            base = [a["roles"][role][key] for a, _ in pairs]
            staged = [b["roles"][role][key] for _, b in pairs]
            differences = [round(b-a, 4) for a, b in zip(base, staged)]
            return dict(immediate=base, staged=staged, staged_minus_immediate=differences,
                        median_change=round(median(differences), 5))
        return dict(selected_array_bytes={k: metric(k) for k in MEMORY},
                    diagnostic_ms={k: metric(k) for k in COST},
                    state_codes=[[row["roles"][role]["body_registered"], row["roles"][role]["body_section"]]
                                 for row in ordered])

    return dict(route="Windward v3 BedFingerprint, fixed 30 Hz PIE",
                coast_shots_flag=True, screenshot_receipts=0,
                observations=len(all_runs), warning_records=sum(r["warnings"] for r in all_runs),
                matched=["ground_section", "ocean_section", "bed", "channel"],
                cost_pairs=len(pairs), chronological_order=["staged" if x["stage"] else "immediate" for x in ordered],
                worlds={role: summarize(role) for role in ROLES} if pairs else {},
                peak_process_bytes=None, walkable_floor=None, speedup_verified=False)


def analyze(control, candidate, audits):
    check(len(audits) <= 24 and len(audits) % 2 == 0)
    def load(path, mode):
        return read(path, mode=mode, bed=True, current=True)
    v = [load(control, "verify"), load(candidate, "verify")]
    check(not v[0]["stage"] and v[1]["stage"])
    return compare(v, [load(path, "audit") for path in audits])


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("control", help="GroundVerify with GroundImmediate")
    cli.add_argument("candidate", help="GroundVerify with staged ocean buffers")
    cli.add_argument("audits", nargs="*", help="Complete adjacent audit pairs, sorted internally by map load")
    try:
        print(json.dumps(analyze(**vars(cli.parse_args())), allow_nan=False, indent=2))
    except (ValueError, OSError, TypeError, KeyError, IndexError, OverflowError):
        cli.error("Incomplete, incompatible or ambiguous Windward staging evidence")

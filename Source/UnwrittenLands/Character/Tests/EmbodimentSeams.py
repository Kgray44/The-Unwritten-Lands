"""Check sampled tunic and cloak triangle crossings on the 24 Hz Wardrobe route.

python -B EmbodimentSeams.py [Local/Original.log] Local/Contact.log

Use -CheckExplorerMantle -CheckExplorerSeams on both runs. Add
-OriginalCloakStudy only on the optional control. The survey runs in the
post-tick callback before Shot. The screenshot may render a tick later.
"""
import argparse
import math
from pathlib import Path
import re

import EmbodimentMantle as mantle


ORIGINAL = {"-OriginalCloakStudy","-NoTunicContactStudy"}
WORN = [i for i in range(50) if i not in (12, 13)]
JUMP = range(22, 29)
ZONES = ("collar", "shoulder", "back", "hem", "pin")
EVENT = re.compile(r"\[\s*(\d+)\]Log\w+: (?:Display: )?EMBODY_(TUNIC|YOKE|SEAM|TAKE) (.*)$")
SEAM = re.compile(
    r"shot=(\d+) lod=(\d+) tunic=(\d+) cloak=(\d+) pairs=(\d+) "
    r"collar=(\d+) shoulder=(\d+) back=(\d+) hem=(\d+) pin=(\d+) "
    r"first=([^, ]+),([^, ]+),([^, ]+) speed=(\S+)")


def survey(data):
    match = SEAM.fullmatch(data)
    mantle.require(match, f"Malformed seam sample {data}")
    keys = ("shot", "lod", "tunic", "cloak", "pairs", *ZONES)
    row = dict(zip(keys, map(int, match.groups()[:len(keys)])))
    x, y, z, speed = map(float, match.groups()[len(keys):])
    mantle.require(all(map(math.isfinite, (x, y, z, speed))) and speed >= 0 and
                   row["tunic"] > 0 and row["cloak"] > 0 and
                   row["pairs"] == sum(row[k] for k in ZONES) <= row["tunic"] * row["cloak"],
                   f"Inconsistent seam sample {data}")
    row["speed"] = speed
    return row


def parse(text, original=False):
    run = mantle.parse(text)
    mantle.require("-CheckExplorerSeams" in run.flags and len(ORIGINAL & run.flags) == int(original),
                   "Require -CheckExplorerSeams and select a single comparison switch only on the control")
    rows = {}
    fit = latest = pending = None
    counts = []
    for line in text.splitlines():
        event = EVENT.search(line)
        if not event:
            continue
        raw, kind, data = event.groups()
        frame = int(raw)
        if kind == "TUNIC":
            match = re.fullmatch(r"samples=(\d+) live=([01]) lod=(-?\d+) source=(mesh|pattern|off)", data)
            mantle.require(match and fit is None, f"Invalid or repeated tunic record at {raw}")
            samples, live, lod = map(int, match.groups()[:3])
            source = "off" if original else "pattern" if "-TunicPatternStudy" in run.flags else "mesh"
            mantle.require(match[4] == source, f"Expected {source} contact, got {match[4]}")
            valid = live == 0 if original else live == 1 and samples > 0 and lod >= 0
            mantle.require(valid, f"Unexpected contact state at {raw} ({data})")
            fit = frame, lod
            counts.append(samples)
        elif kind == "YOKE":
            # VerifyYoke logs the fit immediately before its corresponding yoke.
            mantle.require(fit and fit[0] == frame and pending is None,
                           f"Missing matching tunic record at {raw}")
            latest, fit = fit, None
        elif kind == "SEAM":
            row = survey(data)
            i = row["shot"]
            mantle.require(pending is None and i in WORN and i not in rows and latest and
                           (frame - latest[0]) % 1000 <= 1 and (original or latest[1] == row["lod"]),
                           f"Unexpected, duplicate or stale seam survey for take {i}")
            pending = frame, i
            rows[i] = row
        else:
            i = int(data.split()[0])
            mantle.require(pending == ((frame, i) if i in WORN else None),
                           f"Survey must immediately precede the matching worn take {i}")
            pending = None
    mantle.require(list(rows) == WORN and pending is None and fit is None and
                   len(counts) == len(run.samples), "Incomplete seam or tunic evidence")
    mantle.require(all(rows[i]["speed"] > 0 for i in JUMP), "Missing sprint or jump movement")
    return run, rows, counts


def report(name, run, rows, counts):
    print(f"{name}  {len(rows)} worn takes, {len(counts)} tunic updates, "
          f"{min(counts)}..{max(counts)} fitted points")
    for title, ids in (("All", WORN), ("Sprint/jump 22-28", JUMP)):
        totals = {k: sum(rows[i][k] for i in ids) for k in ("pairs", *ZONES)}
        affected = [i for i in ids if rows[i]["pairs"]]
        print(f"  {title}  {len(affected)}/{len(ids)} with crossings",
              *(f"{k}={v}" for k, v in totals.items()))
        for i in sorted(affected, key=lambda n: -rows[n]["pairs"])[:3]:
            print(f"    take {i} {mantle.LABELS[i]} request {run.ids[i]:05d}",
                  *(f"{k}={rows[i][k]}" for k in totals if rows[i][k]))
    print("  Sprint/jump take=pairs", *(f"{i}={rows[i]['pairs']}" for i in JUMP))
    return sum(row["pairs"] for row in rows.values())


def check(candidate, control=None):
    print("Post-tick samples precede Shot. Requested screenshot IDs are visual review references only.")
    trial, rows, counts = parse(candidate.read_text(encoding="utf-8-sig"))
    if control:
        base, before, old_counts = parse(control.read_text(encoding="utf-8-sig"), original=True)
        mantle.require(base.flags-ORIGINAL == trial.flags and base.size == trial.size,
                       "Route flags or screenshot dimensions differ")
        for i in WORN:
            mantle.require(all(before[i][k] == rows[i][k] for k in ("lod", "tunic", "cloak")),
                           f"Different LOD or triangle counts at take {i}")
        report(control.name, base, before, old_counts)
    remaining = report(candidate.name, trial, rows, counts)
    mantle.require(remaining == 0, f"Candidate has {remaining} sampled crossing pairs")
    print("EMBODY_SEAMS PASS zero crossing pairs across 48 sampled poses")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("control", type=Path, nargs="?")
    parser.add_argument("candidate", type=Path)
    args = parser.parse_args()
    try:
        check(args.candidate, args.control)
    except (ValueError, OSError) as exc:
        parser.error(str(exc))

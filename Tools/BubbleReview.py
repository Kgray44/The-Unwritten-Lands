"""Verify that only overlapping boot bubbles lost opacity on a matched Windward crossing."""
from pathlib import Path
import re
import sys

from FoamPixels import images
from FoamReview import batch, inspect
from RiffleReview import rows


def reductions(log):
    clocks = {row.split()[0] for row in rows(log, "RIBBON")}
    records = {}
    for row in rows(log, "BUBBLES"):
        found = re.fullmatch(r"t=(\d+\.\d{5}) pairs=(\d+) changed=(\d+) pieces=(\d+) sum=(\d+) max=(\d+)", row)
        if not found or "t="+found[1] not in clocks or found[1] in records:
            raise ValueError("Missing, repeated or malformed foam frame: "+row)
        pairs, changed, pieces, total, peak = map(int, found.groups()[1:])
        # Ten active leg tracks at most. Four pieces per track, with
        # same-track overlaps ignored and original alpha no higher than .47.
        if not (2 <= pieces <= 40 and 1 <= pairs <= pieces*(pieces-1)//2
                and changed <= min(pieces, 2*pairs) and peak <= 120
                and max(peak, changed) <= total <= changed*peak):
            raise ValueError("Out-of-range foam reduction: "+row)
        records[found[1]] = (changed, total, peak)
    bend = [value for stamp, value in records.items() if 18.6 <= float(stamp) < 18.97 and value[0]]
    if not bend:
        raise ValueError("No measured coverage change at the right shin")
    return len(records), len(bend), max(x[2] for x in bend)


def compare(before, after):
    if "-SeparateBootFoam" in before or rows(before, "BUBBLES") or "-SeparateBootFoam" not in after:
        raise ValueError("Need control first, then separated boot foam")
    for log in (before, after):
        if not all(token in log for token in ("-RibbonFilm", "-RibbonAudit", "GENESIS_CONTACT_SURVEY PASS",
                                               "GENESIS_ISLAND digest=84a44bd3", "LogExit: Exiting")):
            raise ValueError("Missing Windward crossing")
        inspect(log)
    for key in ("FOAM_BATCH", "RIBBON", "LEG_FOAM", "RIFFLE", "FOAM_VIEW"):
        reference = rows(before, key)
        if not reference or reference != rows(after, key):
            raise ValueError("Unexpected change in "+key)
    views = [(label, camera) for label, camera, _ in images(after)]
    if len(views) != 50 or views != [(label, camera) for label, camera, _ in images(before)]:
        raise ValueError("Mismatched clock or framing")
    print(batch(after, before))
    frames, bend, peak = reductions(after)
    print(f"PASS {frames} frames with overlapping wakes. {bend} changed frames at the shin, "
          f"largest opacity reduction there {peak}/255. Inspect the actual frames separately.")


if __name__ == "__main__":
    compare(*(Path(path).read_text(encoding="utf8", errors="replace") for path in sys.argv[1:]))

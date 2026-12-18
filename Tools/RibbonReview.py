"""Check matched straight and traced foam routes. Both need the full Ford survey."""
from pathlib import Path
import re
import sys

from FoamReview import batch, inspect
from FoamPixels import images


def review(before, after):
    if "-StraightFoam" not in before or "-StraightFoam" in after or "-RibbonAudit" not in after:
        raise ValueError("Missing traced tail")
    def bend(data):
        views = [v for action,v,_ in images(data) if action=="bend"]
        if "-RibbonFilm" not in data or len(views)!=36 or any(
                abs(v["t"]-(17.8+i/30.))>.0001 for i,v in enumerate(views)):
            raise ValueError("Need the 36 matched bend images at 30 Hz")
        return views
    if bend(before)!=bend(after):
        raise ValueError("Different bend view or clock")
    for data in (before, after):
        print(inspect(data))
    print(batch(after, before))
    def probes(data):
        return re.findall(r"GENESIS_FOAM_BATCH (.*)", data)
    if probes(before) != probes(after):
        raise ValueError("Different probe count, wetness or time")
    rows = re.findall(r"GENESIS_RIBBON t=([.\d]+) drawn=(\d+) trimmed=(\d+) legs=(\d+) "
                      r"turn_cm=([.\d]+) vertices=(\d+)", after)
    drawn = legs = trimmed = peak = high = 0
    if len(rows) < 1000 or len(rows) != after.count("GENESIS_RIBBON "):
        raise ValueError("Incomplete ribbon audit")
    for t,d,n,l,b,v in rows:
        d,n,l,v = map(int, (d,n,l,v))
        # Each live leader has three potential trailing patches and four vertices per patch.
        if v % 4 or v > 768 or l > d or d+n != 3*(v//4-d):
            raise ValueError(f"Unexpected submission at {t}")
        drawn += d
        legs += l
        trimmed += n
        peak = max(peak, float(b))
        high = max(high, v)
    if not 0 < legs < drawn or not trimmed or peak <= .1:
        raise ValueError("Need moving leg, ambient, curved and partial trails")
    print(f"PASS {len(rows)} frames, {drawn} trailing patches including {legs} from legs, "
          f"{trimmed} skipped, max lateral offset {peak:.3f} cm, peak vertices {high}/768")


if __name__ == "__main__":
    review(*(Path(p).read_text(errors="replace") for p in sys.argv[1:]))

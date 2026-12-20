"""Check the V6 204 reference capture and the axial force fixture independently.

Read-only. The recorded surface is a starting pose only. It cannot approve
chuck engagement, motion, debris exclusion, edits or operator reactions.
"""
import csv
import math
from pathlib import Path
import struct
import sys

MAPLE = 9537249463935028319
SOFT = 9537249463937199296
HEADER = (3, 204, 0x54530107, 0x845B1DDB, 0x7A44F0A524E30890, 9, 477, 0x935B84B7DB428FE9)


def require(test, message):
    if not test:
        raise ValueError(message)


def check(claims, rows):
    require(tuple(map(int, claims[0].split())) == HEADER, "other forest or receipt")
    words = list(HEADER[:-1])
    events = set()
    for line in claims[1:]:
        fields = line.split()
        require(len(fields) == 9, "missing disc")
        ids = list(map(int, fields[:4]))
        words.extend(ids)
        for value in fields[4:]:
            words.append(struct.unpack("<Q", struct.pack("<d", float(value)))[0])
        if ids[1] == 452:
            events.add(ids[0])
    stamp = 14695981039346656037
    for word in words:
        stamp = ((stamp ^ word) * 1099511628211) & ((1 << 64) - 1)
    require(len(claims) == 478 and stamp == HEADER[-1], "changed V6 event or exclusion disc")

    floor = {}
    viable = set()
    for key in events:
        keel = [r for r in rows if int(r["Event"]) == key]
        require([int(r["Station"]) for r in keel] == list(range(11)), "keel order")
        decay = float(keel[0]["Decay"])
        require(0 <= decay <= 1 and all(float(r["Decay"]) == decay and int(r["Form"]) == 452
                and float(r["RadiusM"]) == .035 and -.050 <= float(r["ClearanceM"]) <= -.011
                for r in keel), "contact or decay")
        if .22 <= decay < .47:
            viable.add(key)
        floor[key] = [(float(r["X"]), float(r["Y"]), float(r["Z"]) + float(r["ClearanceM"]))
                      for r in keel]
    require(SOFT in events and viable == {MAPLE}, "wrong weathered trunk")
    points = floor[MAPLE]
    delta = tuple((b - a) / 10 for a, b in zip(points[0], points[-1]))
    require(abs(math.hypot(*delta) - .5) < 1e-8, "station spacing")
    require(all(math.dist(p, tuple(a + i * b for a, b in zip(points[0], delta))) < 1e-8
                for i, p in enumerate(points)), "skewed source bed")
    # No cross-slope credit. This bound brackets any cross-slope allowed
    # by the surveyed tangent. The assumed dry coefficients are test inputs.
    weight = 450 * 9.80665
    incline = -delta[2] / .5
    slope = weight * incline
    normal = weight / math.sqrt(1 + .23 ** 2)
    strong = weight * .42 + slope
    weak = math.sqrt((normal * .42) ** 2 - (weight * .23) ** 2) + slope
    ideal = .8 * 30.8 / .028
    require(strong + 450 * 2.4 < ideal * 4 and strong > ideal * 2, "incorrect drive range")
    return (incline, weak, strong, ideal * 2, ideal * 4)


def main(folder):
    claims = (folder / "Wildwood-LiveClaims.txt").read_text().splitlines()
    with (folder / "Wildwood-Keel.csv").open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    result = check(claims, rows)
    print("event %d, 477 discs, incline %.9f, conservative breakaway range %.2f..%.2f N, "
          "stock/low ideal %.2f/%.2f N" % ((MAPLE,) + result))
    index = next(i for i, r in enumerate(rows) if int(r["Event"]) == MAPLE)
    for name, value in (("Decay", ".73"), ("RadiusM", "0"), ("Z", "1.0"), ("Station", "2")):
        bad = rows.copy()
        bad[index] = dict(bad[index], **{name: value})
        try:
            check(claims, bad)
        except ValueError:
            continue
        raise AssertionError(name)
    try:
        check(claims[:-1], rows)
    except ValueError:
        print("PASS capture and five veto controls. No live movement grant.")
        return
    raise AssertionError("missing claim")


if __name__ == "__main__":
    main(Path(sys.argv[1]))

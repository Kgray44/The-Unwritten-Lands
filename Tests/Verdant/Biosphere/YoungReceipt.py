"""Check the two portable CSVs against fixed A22 grants and recorded prior decks.

python -B YoungReceipt.py <replay-root> <evidence-dir>
Uses existing logs only. Does not launch the editor or a packaged game.
"""
import csv
import re
import sys
from pathlib import Path

if not __debug__:
    raise RuntimeError("Assertions required")

DECKS = {
    # digest, proposals, accepted, proposal hash, accepted hash, earlier A22 comparison
    "Ridge": ("cdc194a5", (52, 25, 71, 53), (52, 25, 69, 52),
              "c27c7bb0282a0aa0", "3d21fe42f05b2e8b", None),
    "Wildwood": ("845b1ddb", (53, 32, 70, 53), (53, 32, 66, 50),
                 "7217f76fb29ae9bd", "f2d44a499bf48a63", "SaplingsB"),
    "Corrie": ("996ef6ce", (37, 24, 52, 33), (36, 24, 51, 33),
               "c24bf7941d2affa1", "9df4eb3d10e1d4d7", "MarginsB"),
}
FORMS = ("CandleFir", "ShadeFir", "BowHemlock", "LayerHemlock")


def ids(rows):
    h = 14695981039346656037
    for row in rows:
        for field in ("Id", "Code"):
            h = ((h ^ int(row[field])) * 1099511628211) & ((1 << 64)-1)
    return f"{h:016x}"


def read(path):
    return path.read_text(encoding="utf-8", errors="replace")


def prior(text, name, digest, replay, visits):
    def same(prefix, body):
        hits = re.findall(r"\b"+re.escape(prefix)+r" ([^\n]*)", text)
        assert len(hits) == visits and all(v == body or v.startswith(body+" ") for v in hits), (prefix, hits)
    snapshot, = re.findall(rf"^{name} \w+/{digest} canopy=(\w+)$", replay, re.M)
    trees, key, floor, outside, spikes = re.search(
        rf"world={digest} trees=(\d+) id=(\w+).*prior=(\d+) outside=(\d+) spikes=(\d+)", replay).groups()
    small, offered, low, bush, trial, brush = re.search(
        rf"canopy={snapshot}\nprior (\d+)/(\d+) (\w+) brush (\d+)/(\d+) (\w+)", replay).groups()
    same("WILDWOOD_LITTER building=1", f"digest={digest} snapshot={snapshot}")
    same("WILDWOOD_REGROWTH", f"proposed={offered} added={small} ids={low}")
    same("WILDWOOD_COPSE", f"proposed={trial} added={bush} ids={brush}")
    assert re.findall(r"WILDWOOD_FOREST digest=(\w+) trees=(\d+) .*? ids=(\w+)", text) == [
        (digest, trees, key)]*visits
    assert re.findall(r"WILDWOOD_FLOOR roots=(\d+) outside=(\d+) trunks=\d+ lupines=(\d+)", text) == [
        (floor, outside, spikes)]*visits
    assert "WILDWOOD_EXTRA " not in text and "WILDWOOD_YOUNG code=44" not in text


def check(root, evidence):
    replay = {mode: read(root/mode/"log.txt") for mode in ("fast", "precise")}
    assert (root/"fast/Young.csv").read_bytes() == (root/"precise/Young.csv").read_bytes()
    rows = list(csv.DictReader(read(root/"fast/Young.csv").splitlines()))
    assert len(rows) == 555
    for name, (digest, offered, counts, proposals, accepted, survey) in DECKS.items():
        layer = [r for r in rows if int(r["Digest"]) == int(digest, 16)]
        assert len(layer) == len({r["Id"] for r in layer}) == sum(offered)
        assert {r["Mask"] for r in layer} == {"accepted", "stone"}
        kept = [r for r in layer if r["Mask"] == "accepted"]
        assert ids(layer) == proposals and ids(kept) == accepted
        prior(read(evidence/f"118-{name}WalkGroundA.log"), name, digest, replay["precise"], 2)
        prior(read(evidence/f"125-{name}Smoke.log"), name, digest, replay["fast"], 1)
        # Previous juvenile-only section of a larger editor study, before
        # the independent margin section. No proposed 126 admission inferred.
        history = read(evidence/f"118-WildwoodWalk{survey}.log") if survey else ""
        if history:
            assert f"WILDWOOD_EXTRA layer=Juvenile proposed={len(layer)} added={len(kept)} ids={accepted}" in history
        for i, form in enumerate(FORMS):
            code = i+441
            a, b = ([r for r in group if int(r["Code"]) == code] for group in (layer, kept))
            assert (len(a), len(b)) == (offered[i], counts[i])
            if history:
                assert f"WILDWOOD_SITE code={code} id={b[0]['Id']} " in history
                assert f"WILDWOOD_YOUNG code={code} form=Underspray_{form} total={len(b)} class=1" in history
            line = f"{name} {code} proposed={len(a)} {ids(a)} added={len(b)} ids={ids(b)}"
            assert all(line in text.splitlines() for text in replay.values())
            print(line)
        print(name, len(layer), len(kept), proposals, accepted)
    print("PASS A22 rows, 118 and 125 prior decks, earlier Wildwood and Corrie editor juvenile sections")


if __name__ == "__main__":
    check(*map(Path, sys.argv[1:]))

"""Offline comparisons only. No package writes, menu admission or native replay."""
import csv
from pathlib import Path
import re
import sys


def compare(directory):
    def read(mode):
        with (directory / ("RidgeReplay_"+mode) / "trees.csv").open(newline="", encoding="ascii") as src:
            return [(int(row[0]), int(row[1]), *map(float, row[2:])) for row in csv.reader(src)]
    a, b = read("precise"), read("fast")
    assert len(a) == len(b) == 1446 and all(x[:2] == y[:2] for x, y in zip(a, b))
    delta = [max(abs(x[k]-y[k]) for x, y in zip(a, b)) for k in range(2, 7)]
    assert max(delta) < 1.e-10
    print("bit-different transforms", sum(x != y for x, y in zip(a, b)), "max XYZ yaw scale", *delta)


def rock(data, snapshot):
    # One direct editor walk. No menu arrival is inferred or manufactured.
    required = (
        "VALLEY_READY recipe=8 available=1 producer=54530116 digest=cdc194a5",
        "WILDWOOD_DISPLAY generation=3",
        "WILDWOOD_CANOPY parents=1446 snapshot="+snapshot,
        "WILDWOOD_LITTER building=1 digest=cdc194a5 snapshot="+snapshot,
        "WILDWOOD_LITTER bound=1",
        "WILDWOOD_FOREST digest=cdc194a5 trees=1446 bodies=1366 outside=1406 groups=13 ids=128116e085d8e493",
        "WILDWOOD_VALE forms=18 moss=1 berries=1",
        "WILDWOOD_LOWBUSH mesh=SM_Lowbush_FeatherMat count=610 prefix=0 class=0",
        "WILDWOOD_LOWBUSH mesh=SM_Lowbush_WhortleFull count=1739 prefix=100 class=1",
        "WILDWOOD_TREAD cushions=1",
        "WILDWOOD_SCARPS accepted=551 visible=483 omitted=68 groups=3",
        "WILDWOOD_REGROWTH proposed=7106 added=6464 ids=61e30bfaf0a332ea",
        "WILDWOOD_COPSE proposed=332 added=312 ids=2f034c04d7e7e877",
        "WILDWOOD_FLOOR roots=16268 outside=15505 trunks=1366 lupines=627 faces=250566 patches=101",
        "WILDWOOD_CROWNS slot=0 mesh=SM_SpruceFlush_Spire count=222",
        "WILDWOOD_CROWNS slot=1 mesh=SM_SpruceFlush_Drawn count=223",
        "WILDWOOD_CROWNS slot=2 mesh=SM_SpruceFlush_Relay count=226",
    )
    if re.search(r"CORRIE_RELIEF|LANDSCAPE stock fallback|WILDWOOD_\w+ (?:fallback|rejected)", data):
        return False
    for marker in required:
        if len(re.findall(re.escape(marker)+r"(?=\s|$)", data)) != 1:
            return False
    forms = sorted((int(k), int(n)) for k, n in re.findall(r"WILDWOOD_HERB code=(\d+) form=\w+ stems=(\d+)", data))
    expected = [162,140,563,687,853,870,316,292,1031,1360,1639,1216,420,235,93,227,968,1248]
    return forms == list(enumerate(expected, 501))


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("enable assertions")
    compare(Path(sys.argv[1]))
    log = Path(sys.argv[2]).read_text(encoding="utf-8", errors="replace")
    editor = "b9fac58170fe6347"
    assert rock(log, editor) and not rock(log, "bd64c81665605191")
    for key, replacement in (
        ("54530116", "54530118"), ("cdc194a5", "845b1ddb"),
        ("snapshot="+editor, "snapshot=4582a3e09e605875"),
        ("building=1 digest=cdc194a5 snapshot="+editor, "building=1 digest=cdc194a5 snapshot=0"),
        ("2f034c04d7e7e877", "0"), ("61e30bfaf0a332ea", "0"),
        ("SM_SpruceFlush_Relay", "SM_SpireCrown_Relay"), ("prefix=100", "prefix=0"),
        ("FeatherMat count=610", "FeatherMat count=611"), ("cushions=1", "cushions=10"),
        ("BronzeDrop stems=93", "BronzeDrop stems=92")
    ):
        assert key in log and not rock(log.replace(key, replacement), editor)
    for suffix in ("CORRIE_RELIEF", "WILDWOOD_CROWNS fallback=Spire", "LANDSCAPE stock fallback",
                   "WILDWOOD_ART rejected=Folia", "WILDWOOD_DISPLAY generation=3"):
        assert not rock(log+"\n"+suffix, editor)
    print("PASS RockA direct editor walk and negative controls. No Windows smoke inferred.")

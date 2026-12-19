"""Check how Windows publication treats a single menu arrival and save.
Use the original 113/114 editor walks as parser fixtures only.
"""
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools"))
from Package import UPLAND_COUNTS, VALLEYS, valley_ready
from Cove import BOOK, UPLANDS, book_route


def excerpt(path):
    # Stop the editor sequence after K, before N and B, and omit the extra
    # Cancel and reopen keys on Bluff. No fabricated Windows execution.
    text = path.read_text(errors="replace")
    assert text.count("VALLEY_GENESIS recipe=8") == 2
    assert "LogExit: Exiting." in text
    first = text.split("CsvExecCommand : Input.+key N", 1)[0]
    first = re.sub(r"^.*\[(?:221|226)\].*GENESIS_BOOK key=Enter handled=1.*$", "", first, flags=re.M)
    return first + "\n" + text[text.rindex("LogExit: Exiting."):]


def check(root):
    plain = ("Crowns", "Fracture")
    varied = (*plain, "Variety")
    for place, old in (("Cove", "113-CoveWalkA"), ("Birch", "113-BirchWalkA"), ("Bluff", "114-BluffWalkA")):
        original = excerpt(root / (old + ".log"))
        assert valley_ready(original, place, plain), old
        assert valley_ready(original, place, varied) == (place == "Cove")
        if place == "Cove":
            continue
        data = excerpt(root / f"114-{place}WalkB.log")
        assert valley_ready(data, place, varied), place
        assert not valley_ready(data, place, plain)
        assert not valley_ready(data, place, ("Variety", "Fracture"))
        rows = re.findall(r"^.*ARBOR V8 group=.*$", data, re.M)
        for row in rows:
            for invalid in ("", row + "\n" + row, row.replace("mesh=SM_", "mesh=Wrong_"),
                            re.sub(r"count=\d+", "count=0", row)):
                assert not valley_ready(data.replace(row, invalid), place, varied)
        for marker in ("ARBOR A4 original=301", "VALLEY_PILOT proxies=", "WILDS_COVE digest=",
                       "VALLEY_RETURN action=saved", "VERDANT_PILOT_PROOF ids="):
            assert not valley_ready(data.replace(marker, "missing"), place, varied)
        print("PASS", place, len(rows), "subgroups and rejection cases")


def check_uplands(root, suffix):
    assert tuple(BOOK) == (*VALLEYS, "Wildwood")
    assert tuple(UPLANDS) == tuple(UPLAND_COUNTS)
    varied = ("Crowns", "Fracture", "Variety")
    for place in UPLANDS:
        route = book_route("menu", place)
        assert route.count("Genesis.BookRoute Down,") == 3 + list(BOOK).index(place)
        counts = UPLAND_COUNTS[place]
        assert sum(counts) == VALLEYS[place][8] and sum(bool(n) for n in counts) == UPLANDS[place]
        if not suffix:
            continue
        data = excerpt(root / f"116-{place}Walk{suffix}.log")
        assert [p for p in VALLEYS if valley_ready(data, p, varied)] == [place]
        for marker in ("producer=54530104", "UPLANDS digest=", "ARBOR A4 original=302",
                       "VERDANT_PILOT_PROOF ids=", "VALLEY_PILOT proxies=", "VERDANT_ARRIVAL placed=1",
                       "VALLEY_RETURN action=saved", "WILDS_COVE digest=", "GENESIS_REACH prepared=1"):
            assert not valley_ready(data.replace(marker, "missing"), place, varied), (place, marker)
        for row in re.findall(r"^.*ARBOR V8 group=.*$", data, re.M):
            assert not valley_ready(data.replace(row, ""), place, varied)
        print("PASS", place, "first visit and negative cases")


if __name__ == "__main__":
    check(Path(sys.argv[1]))
    check_uplands(Path(sys.argv[1]), sys.argv[2] if len(sys.argv) > 2 else None)

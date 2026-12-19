"""Verify the read-only site survey before the mixed forest starts regrowth."""
import re
import sys
from pathlib import Path
from Dense import check

# Counts and complete ordered volume receipts from the exact live-input replay.
screens = {
    "Wildwood": (15, 3, 6, 477, "935b84b7db428fe9"),
    "Corrie": (17, 0, 4, 292, "fba3cc9e3a8e10b2"),
    "Ridge": (21, 2, 3, 230, "27500f930539f60c"),
}


def review(root, label, denied=False, fresh=False, places=screens):
    for place in places:
        offers, lanes, logs, parts, receipt=screens[place]
        if fresh and place=="Ridge":
            lanes,parts,receipt=1,206,"d83e805d757882c0"
        path = root / f"118-{place}Walk{label}.log"
        check(path, place, 2, True)
        data = path.read_text(errors="replace")
        assert "LogExit: Exiting." in data and not re.search(r"Fatal error|: Error:|Ensure condition", data)
        expected = (f"WOODLAND_FIRST preview=1 offers={offers} lanes={lanes} logs={logs} "
                    f"arches={lanes} tested={parts} veto=0 stamp={receipt} granted=0")
        if denied and place=="Ridge":
            expected = ("WOODLAND_FIRST preview=0 offers=21 lanes=1 logs=0 arches=0 "
                        "tested=0 veto=0 stamp=0000000000000000 granted=0")
        for view in data.split("VALLEY_GENESIS recipe=8")[1:]:
            if fresh and place=="Ridge":
                assert view.count("WOODLAND_LANE key=1103724533 station=0 ")==1
                assert view.count("WOODLAND_HOLD stone=1 x=-125.04169 y=52.40019 r=0.15000")==1
            assert view.count("WOODLAND_FIRST ") == view.count(expected) == 1
            assert view.index("WOODLAND_PRIOR ") < view.index(expected) < view.index("WILDWOOD_BRAKES ")
            assert view.count("WOODLAND_MIDSTORY ready=1 ") == 1
        if denied and place=="Ridge":
            print(place,"expected rejection before physical grants")
            continue
        print(place, logs, "logs", lanes, "entrances", parts, "volumes, no grants")


if __name__ == "__main__":
    assert sys.argv[3:] in ([], ['--ridge-denied'], ['--fresh'])
    review(Path(sys.argv[1]), sys.argv[2], '--ridge-denied' in sys.argv, '--fresh' in sys.argv)

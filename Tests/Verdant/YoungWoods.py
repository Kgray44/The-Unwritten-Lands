"""Standalone mixed forest, plus its independent editor-only early planting control."""
import re
import sys
from pathlib import Path

from Dense import Package, check
from FirstSurvey import screens

# The original host inventory, projected whole-site sets and editor replay.
early = {
    "Wildwood": ("9840758fb45879d0", (280,121,72,"e6b20b34dc009313"),
                 ("38657 31982 7a834a8c34b6b342", "461 362 42db65a8992e785f",
                  "765 709 a2f218b3e240a952", "9534 9280 e7f92a7121332086", "21157 21157 689a87e9371f25db")),
    "Corrie": ("ac90b91b5634d864", (231,98,49,"4c0e4997680bd5bb"),
               ("29717 24538 c194a57c965ed290", "364 306 900c8327feaba81f",
                "550 516 2f03ffeaa27d1d74", "4349 4229 106ecc882c5afb16", "12732 12718 5d441f8fa5ab42de")),
    "Ridge": ("217c4cba6137bbe3", (349,100,45,"8071c7f370cb864e"),
              ("35915 29039 99daa00a36d738ed", "435 353 87f375d860c7fd8c",
               "627 585 88f972f5603db73a", "8738 8412 9b9b25a94de010d5", "18181 18172 718969581635cdc8")),
}


def verify(path, place, reserved=False):
    data = path.read_text(errors="replace")
    assert "LogExit: Exiting." in data and not re.search(
        r"Fatal error|: Error:|Ensure condition|REGION_REJECT|WOODLAND_MIDSTORY ready=0", data)
    start, first, second = data.split("VALLEY_GENESIS recipe=8")
    saves = re.findall(r"VALLEY_RETURN action=(saved|visited) version=8 id=(\w+) digest=(\w+) x=([\d.-]+) y=([\d.-]+)", data)
    assert len(saves)==4 and [p[0] for p in saves]==["saved","visited"]*2
    assert len({p[1:3] for p in saves})==1 and saves[2][1:]==saves[3][1:] and float(saves[2][3])>4500
    if not reserved:
        check(path, place, 2, True)
    for visit in (first,second):
        assert visit.count("WOODLAND_CANOPY complete=1")==1
        if not reserved:
            assert Package.midstory_ready(visit,place)
            for key in ("WOODLAND_MIDSTORY ready=1", "WOODLAND_YOUNG_READY extra=",
                        Package.MIDSTORY[place][3], "groups=3 work_ms="):
                assert not Package.midstory_ready(visit.replace(key, "missing"), place)
            continue
        assert not Package.midstory_ready(visit, place)
        prefix, (fir,hemlock,birch,ids), layers = early[place]
        count = fir + hemlock + birch
        offers, lanes, logs, parts, stamp = screens[place]
        if place=="Ridge":
            lanes,parts,stamp=1,206,"d83e805d757882c0"
            assert visit.count("WOODLAND_LANE key=1103724533 station=0 ")==1
        prior, = re.findall(r"WOODLAND_PRIOR .*?count=(\d+) stamp="+prefix,visit)
        markers = (f"WOODLAND_FIRST preview=1 offers={offers} lanes={lanes} logs={logs} arches={lanes} "
                   f"tested={parts} veto=0 stamp={stamp} granted=0",
                   f"WOODLAND_EARLY count={count} ids={ids} parts={parts} stamp={stamp} holds={int(prior)+parts+count} ",
                   f"WOODLAND_MIDSTORY ready=1 count={count} fir={fir} hemlock={hemlock} birch={birch} ids={ids} ",
                   f"WOODLAND_FIRST_REVEAL count={count} groups=3", "WOODLAND_REVEAL first=0 ")
        assert all(visit.count(m)==1 for m in markers)
        order = [visit.index(m) for m in markers]
        assert order==sorted(order) and order[3]<visit.index("CsvExecCommand : Input.+key W")
        for name, expected in zip(("REGROWTH","COPSE","EXTRA layer=Juvenile","DRIFTS","BRAKES"),layers):
            got, = re.findall(rf"WILDWOOD_{name} proposed=(\d+) added=(\d+) ids=(\w+)", visit)
            assert " ".join(got)==expected, (name,got)
    print(place,"reserved" if reserved else "ordinary","arrival and return PASS")


if __name__=="__main__":
    root = Path(sys.argv[1])
    assert sys.argv[3] in ("ordinary","reserved")
    for place in sys.argv[4:] or early:
        verify(root/f"118-{place}Walk{sys.argv[2]}.log", place, sys.argv[3]=="reserved")

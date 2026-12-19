"""Replay the ordinary v2 menu arrivals, independent of the contact witness."""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/"Tools"))
from Package import brush_ready


def check(data):
    assert "LogExit: Exiting." in data
    assert not re.search(r"Fatal error|Ensure condition|: Error:|REGION_REJECT",data)
    visits=data.split("VALLEY_GENESIS recipe=8")[1:]
    assert len(visits)==2
    for visit in visits:
        assert brush_ready(visit)
        assert not brush_ready(visit+visit)
        for old,new in (("clips=4","clips=0"),("shape=1","shape=0"),
                        ("UNDERBRUSH selected=1","UNDERBRUSH selected=0"),
                        ("UNDERBRUSH grid=1 snapshot=","UNDERBRUSH grid=1 snapshot=f"),
                        ("drawable=1","drawable=0")):
            assert not brush_ready(visit.replace(old,new)),old
    return len(re.findall(r"WOODLAND_SOLE foot=",data))


if __name__=="__main__":
    root=Path(sys.argv[1])
    for place in ("Wildwood","Corrie","Ridge"):
        path=root/("118-"+place+"Walk"+sys.argv[2]+".log")
        print(place,check(path.read_text(errors="replace")),"layered steps, two visits and 12 rejection checks PASS")

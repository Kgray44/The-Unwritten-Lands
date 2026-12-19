"""Qualify combined young growth at the ordinary menu and on saved return."""
import re
import sys
from pathlib import Path
from Nursery import ordinary, Package


def check(data, place):
    assert Package.brushwood_ready(data) and Package.brush_ready(data)
    assert Package.moving_boughs(data) and Package.prepared_woodland(data)
    assert Package.midstory_ready(data, place) and Package.nursery_ready(data, place)
    for field in ("UNDERBRUSH_SWAY active=1", "WOODLAND_BRUSHWOOD active=1 groups=2",
                  "WOODLAND_OFFERS candidates=", "WOODLAND_NURSERY_READY complete=1"):
        assert not Package.brushwood_ready(data.replace(field,"absent"))
    for key in ("UNDERBRUSH_SWAY", "WOODLAND_BRUSHWOOD", "WOODLAND_OFFERS"):
        assert not Package.brushwood_ready(data + key + " duplicate")
    assert not Package.brushwood_ready(data.replace("WOODLAND_BRUSHWOOD active=1 groups=2",
                                                     "WOODLAND_BRUSHWOOD active=1 groups=20"))
    closed = {"Wildwood":1638,"Corrie":522,"Ridge":970}
    assert re.findall(r"WOODLAND_MIDSTORY ready=1 .*? closed=(\d+)",data)==[str(closed[place])]
    return int(re.search(r"WOODLAND_OFFERS candidates=(\d+)",data)[1])


if __name__=="__main__":
    root,tag = Path(sys.argv[1]),sys.argv[2]
    for place in sys.argv[3:] or Package.NURSERY:
        if tag.isdigit():
            data=(root/f"{tag}-{place}Smoke.log").read_text(errors="replace")
            print(place,check(data,place),"Windows offers")
        else:
            ordinary(root,tag,place)
            visits=(root/f"118-{place}Walk{tag}.log").read_text(errors="replace").split("VALLEY_GENESIS recipe=8")[1:]
            counts=[check(data,place) for data in visits]
            assert counts[0]==counts[1]>0
            print(place,counts,"arrival and return offers")

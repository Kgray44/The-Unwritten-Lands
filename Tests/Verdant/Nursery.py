"""Check the ordinary menu, saved return and optional isolated species views."""
from pathlib import Path
import re
import struct
import sys

from YoungWoods import Package, verify

MESHES = ("SM_Compact_SpindleFir", "SM_Compact_Goldstem", "SM_Pocket_FiveNeedle", "SM_Pocket_CopperBud")


def check_visit(data, place):
    assert Package.nursery_ready(data, place), place
    for token in ("patches=", "fir=", "birch=", "pine=", "beech=", "remote=", "ids=", "candidates="):
        row, = re.findall(r"WOODLAND_NURSERY patches=.+", data)
        assert not Package.nursery_ready(data.replace(row, row.replace(token, token+"0")), place)
    done = "WOODLAND_NURSERY_READY complete=1 "
    assert not Package.nursery_ready(data.replace(done, "WOODLAND_NURSERY_READY complete=0 "), place)
    assert not Package.nursery_ready(data + done, place)
    assert not Package.nursery_ready(done + data.replace(done, ""), place)
    assert not Package.nursery_ready(data.replace("WOODLAND_YOUNG_READY ", ""), place)
    assert not Package.nursery_ready(data.replace("WOODLAND_NURSERY patches=", "missing="), place)


def ordinary(root, tag, place):
    path = root/f"118-{place}Walk{tag}.log"
    verify(path, place)
    visits = path.read_text(errors="replace").split("VALLEY_GENESIS recipe=8")[1:]
    assert len(visits)==2
    for i, data in enumerate(visits):
        check_visit(data, place)
        assert Package.prepared_woodland(data)
        ready = data.index("WOODLAND_NURSERY_READY complete=1 ")
        walk = data.index("CsvExecCommand : Input.+key W")
        assert ready < walk, (place,i,"late")
        def frame(pos):
            line = data[data.rfind("\n",0,pos)+1:pos]
            return int(re.match(r"\[.*?\]\[\s*(\d+)\]", line)[1])
        print(place,"return" if i else "arrival",(frame(walk)-frame(ready))%1000,"frames before W")


def stations(root, tag, place):
    key = f"118-{place}Walk{tag}"
    data = (root/f"{key}.log").read_text(errors="replace")
    assert "LogExit: Exiting." in data and not re.search(
        r"Fatal error|: Error:|Ensure condition|REGION_REJECT", data)
    check_visit(data.split("VALLEY_GENESIS recipe=8")[1], place)
    shown = re.findall(r"REGION_PLANT mesh=(\w+) displayed=(\d+) rank=[\da-f]+",data)
    assert shown == [(mesh,str(n)) for mesh,n in zip(MESHES,Package.NURSERY[place][1:5],strict=True)], shown
    for i in range(4,12):
        path = root.parent/"Tests"/f"BookRoute-{key}"/"Saved/Screenshots/WindowsEditor"/f"ScreenShot{i:05d}.png"
        with path.open("rb") as image:
            assert struct.unpack(">II",image.read(24)[16:])==(1280,720)
    print(place, "4 registered meshes and 8 captures PASS")


if __name__=="__main__":
    evidence = Path(sys.argv[1])
    for destination in sys.argv[4:] or Package.NURSERY:
        ordinary(evidence,sys.argv[2],destination)
        if len(sys.argv)>3 and sys.argv[3]!="-":
            stations(evidence,sys.argv[3],destination)

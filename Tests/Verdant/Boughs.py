"""Paired standalone Wildwood canopy test. Inspect the original shots alongside the numbers.

Use Stand at 920, Zenith at 980 and ReadEye at 990, then 13 shots
at 9-frame intervals starting at 1020, 1530 and 2010. Toggle Y at
1150/1151 and 1650/1651. The control uses -WoodlandBoughControl.
"""
import re
import sys
from pathlib import Path

import numpy as np
from PIL import Image

from Nursery import Package, check_visit, verify


def read(root, tag, enabled):
    key = f"118-WildwoodWalk{tag}"
    log = (root/"Evidence"/(key+".log")).read_text(errors="replace")
    assert "LogExit: Exiting." in log and not re.search(
        r"Fatal error|: Error:|Ensure condition|REGION_REJECT|Failed to compile Material", log)
    receipt = "active=1 spruce=3 maple=5 birch=3" if enabled else "active=0 spruce=0 maple=0 birch=0"
    assert log.count("WOODLAND_BOUGHS ")==1 and "WOODLAND_BOUGHS "+receipt in log
    assert Package.moving_boughs(log) == enabled
    assert re.findall(r"GENESIS_WIND rising=(\d)",log)==["1","0"]
    wind = [(float(t),float(v)) for t,v in re.findall(r"WILDS_VIEW clock=([\d.]+) sun=24\.00 wind=([\d.]+)",log)]
    for t0, expected in ((43,6.3),(64.5,13.3),(84.5,6.3)):
        samples = [v for t,v in wind if t0<=t<t0+3]
        assert len(samples)>=2 and set(samples)=={expected}, samples
    site, = re.findall(r"REGION_SITE name=Stand .+",log)
    eye, = re.findall(r"REGION_EYE .+",log)
    assert "direction=90." in eye
    shots = [int(f) for f in re.findall(r'CsvExecCommand : Shot" \[Frame (\d+)\]',log)]
    assert shots[2:]==[start+9*k for start in (1020,1530,2010) for k in range(13)],shots
    directory = root/"Tests"/("BookRoute-"+key)/"Saved/Screenshots/WindowsEditor"
    stats = []
    for group in range(3):
        frames = []
        for k in range(13):
            with Image.open(directory/f"ScreenShot{5+13*group+k:05d}.png") as im:
                assert im.size==(1280,720)
                rgb = np.asarray(im.convert("RGB"))
                frames.append((rgb[:,:,2]>140) & (rgb[:,:,2]>rgb[:,:,0]))
        sky = np.stack(frames)
        # The isolated broadleaf at top and the backlit spruce fringe below.
        # Changes classified here measure shifted silhouettes, not wind speed.
        top = sky[:,95:240,435:855]
        spruce = sky[:,250:400,505:920]
        def shift(mask):
            return 100.*np.mean(mask[1:]!=mask[:-1])
        stats.append([100.*sky.mean(),shift(top),shift(spruce)])
    print(tag, "sky %, adjacent broadleaf / spruce changes in % of each crop")
    print(np.round(stats,3))
    return (site,eye), np.asarray(stats)


if __name__=="__main__":
    root = Path(sys.argv[1])
    if sys.argv[2] == "walk":
        for place in sys.argv[4:] or Package.NURSERY:
            path = root/"Evidence"/f"118-{place}Walk{sys.argv[3]}.log"
            verify(path,place)
            log = path.read_text(errors="replace")
            for data in log.split("VALLEY_GENESIS recipe=8")[1:]:
                check_visit(data,place)
                assert Package.prepared_woodland(data)
                assert data.index("WOODLAND_BOUGHS ") < data.index("CsvExecCommand : Input.+key W")
                assert Package.moving_boughs(data)
                row, = re.findall(r"WOODLAND_BOUGHS .+",data)
                assert not Package.moving_boughs(data+"\n"+row)
                assert not Package.moving_boughs(data.replace(row, row+"0"))
                assert not Package.moving_boughs(data.replace(row, row.replace("active=1","active=0")))
            print(place, "both visits running all three canopy materials PASS")
        sys.exit(0)
    left,original = read(root,sys.argv[2],False)
    right,trial = read(root,sys.argv[3],True)
    assert left==right,(left,right)
    assert np.all(trial[:,1:] > original[:,1:]), "Review displacement in both crops"
    print("Mean change in points", np.round(np.mean(trial-original,axis=0),3))

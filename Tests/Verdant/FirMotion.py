"""Measure the isolated young fir against the sky on the Wildwood 137 route."""
from pathlib import Path
import re
import sys
from PIL import Image
from statistics import mean


def test(root, tag):
    key = f"118-WildwoodWalk{tag}"
    data = (root / "Evidence" / (key + ".log")).read_text(errors="replace")
    assert "LogExit: Exiting." in data and "REGION_REJECT" not in data
    assert "REGION_PLANT mesh=SM_Compact_SpindleFir displayed=482 rank=fc31ae0e" in data
    assert data.count("REGION_SITE name=")==1
    directory = root / "Tests" / ("BookRoute-" + key) / "Saved/Screenshots/WindowsEditor"
    assert re.findall(r"GENESIS_WIND rising=(\d)",data)==["1","0"]
    for second, speed in ((41,6.3),(92,13.3),(115,6.3)):
        assert re.search(rf"WILDS_VIEW clock={second}\.\d+ sun=[\d.]+ wind={speed:.1f} ",data)
    for group in range(3):
        centers = []
        for shot in range(4+6*group,10+6*group):
            with Image.open(directory / f"ScreenShot{shot:05d}.png") as im:
                assert im.size==(1280,720)
                # Upper crown isolated against an unbroken patch of sky.
                xy = [(x,y) for y in range(235,349) for x in range(575,685) if im.getpixel((x,y))[2]<150]
                assert 500<len(xy)<2300 and all(575<x<684 and y>235 for x,y in xy), shot
                centers.append(mean(x for x,y in xy))
        assert max(centers)-min(centers)>2.
        print(group, [round(x,2) for x in centers], "span", round(max(centers)-min(centers),2))


if __name__=="__main__":
    test(Path(sys.argv[1]), sys.argv[2])

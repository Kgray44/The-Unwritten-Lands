"""Measure blue sky and silhouette changes from the in-engine overhead hold.

Use the original 720p clear-weather PNGs. This is a framing-dependent screen
measure, not an island-wide closure estimate or a measurement of wood travel.
"""
from pathlib import Path
import re
import sys
import numpy as np
from PIL import Image


def shots():
    return ("1570:Shot,1594:Shot,1618:Shot,1642:Shot,1666:Shot,1690:Shot,"
            "1714:Genesis.BookRoute ReadEye,1715:Shot,1742:Genesis.BookRoute Resume")


def audit(root, name):
    data=(root/"Evidence"/(name+".log")).read_text(errors="replace")
    assert "LogExit: Exiting." in data and "WILDWOOD_LITTER bound=1" in data
    assert "WILDWOOD_BRAKES proposed=" in data and "WILDWOOD_WIND flex=1.000" in data
    eyes=re.findall(r"REGION_EYE digest=(\w+) detached=1 xyz=([-.,\d]+) direction=([-.\d]+),([-.\d]+) fov=([\d.]+)",data)
    lower,upper,last=eyes[-3:]
    assert upper==last and float(upper[2])==74 and upper[:2]==lower[:2] and upper[3:]==lower[3:]
    frames=[int(i) for i in re.findall(r'CsvExecCommand : (?:Shot|Genesis.BookRoute Frame)" \[Frame (\d+)\]',data)]
    assert frames[-9:]==[1535,1549,1570,1594,1618,1642,1666,1690,1715]
    folder=root/"Tests"/("BookRoute-"+name)/"Saved/Screenshots/WindowsEditor"
    files=sorted(folder.glob("ScreenShot*.png"))
    assert len(files)==len(frames)
    fractions,central,changes=[],[],[]
    for i,path in enumerate(files[-9:]):
        with Image.open(path) as image:
            assert image.size==(1280,720)
            r,g,b=np.asarray(image.convert("RGB"),dtype=np.int16).transpose(2,0,1)
        sky=(b>r+14)&(b>g+3)&(b>138)
        fractions.append(sky.mean())
        central.append(sky[180:540,320:960].mean())
        if i:
            changes.append((initial!=sky).mean())
        else:
            initial=sky
    print(name,upper)
    for label,group in (("blue",fractions),("central",central),("change from first",changes)):
        print(f"{label} {min(group):.2%} to {max(group):.2%}")
    return upper


if __name__=="__main__":
    if sys.argv[1]=="--route":
        from Roam import route
        path=route(sys.argv[2],sample=True).replace("Genesis.BookRoute SpruceBase","Genesis.BookRoute Overhead")
        print(path.split("1560:")[0]+shots())
    else:
        assert len(sys.argv)>=3
        assert len({audit(Path(sys.argv[1]),name) for name in sys.argv[2:]})==1, "unmatched camera"

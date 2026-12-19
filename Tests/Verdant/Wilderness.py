"""Editor-only blind terrain holds from real visits. Never relocate the player."""
import math
from pathlib import Path
import re
import sys

SITES=("Stand", "Zenith", "Square0", "Square1", "Square2", "Square3",
       "ShadeFern", "Margin", "Reach", "TurnBank", "Slope", "Summit", "Resume")


def route(place):
    from Cove import book_route
    cmds=[book_route("menu",place).split("1120:Shot,")[0].rstrip(",")]
    for index,site in enumerate(SITES):
        frame=1120+88*index
        cmds.extend((f"{frame}:Genesis.BookRoute {site}",f"{frame+60}:Genesis.BookRoute ReadEye",f"{frame+61}:Shot"))
    # Stationary 36 s after camera return, game clock at fixed 24 Hz.
    for tick in range(1,10):
        frame=1120+88*(len(SITES)-1)+60+tick*96
        cmds.extend((f"{frame}:Genesis.BookRoute ReadEye",f"{frame+1}:Shot"))
    return ",".join(cmds)


def inspect(root,name):
    from PIL import Image
    import numpy as np
    log=(root/"Evidence"/(name+".log")).read_text(errors="replace")
    assert "LogExit: Exiting." in log and "REGION_REJECT" not in log
    assert "WILDWOOD_LITTER bound=1" in log and "WILDWOOD_BRAKES proposed=" in log
    eyes=re.findall(r"REGION_EYE digest=(\w+) detached=(\d) xyz=([-.,\d]+) direction=([-.\d]+),([-.\d]+) fov=([\d.]+)",log)
    assert len(eyes)==len(SITES)+9
    assert eyes[0][2]==eyes[1][2] and float(eyes[1][3])==90
    assert all(e[1]=="1" for e in eyes[:-10]) and all(e[1]=="0" for e in eyes[-10:])
    assert all(math.dist(tuple(map(float,e[2].split(","))),tuple(map(float,eyes[-1][2].split(","))))<1 for e in eyes[-10:])
    frames=[int(i) for i in re.findall(r'CsvExecCommand : (?:Shot|Genesis.BookRoute Frame)" \[Frame (\d+)\]',log)]
    files=sorted((root/"Tests"/("BookRoute-"+name)/"Saved/Screenshots/WindowsEditor").glob("ScreenShot*.png"))
    assert len(files)==len(frames) and frames[-1]-frames[-10]==864
    assert frames[-len(eyes):-9]==[1181+88*i for i in range(len(SITES))]
    files=files[-len(eyes):]
    squares=re.findall(r"REGION_SAMPLE site=Square(\d) index=\d+ grid=(\d+)",log)
    assert [i for i,_ in squares]==list("0123")
    print(name,"stand and zenith",files[0].name,files[1].name)
    for digit,key in squares:
        i=int(digit)+2
        x,y,z=map(float,eyes[i][2].split(","))
        assert math.hypot(x,y)>=14000 and float(eyes[i][3])==-90
        assert (x>=0)+2*(y>=0)==int(digit) and int(key)==(x/400+128)+256*(y/400+128)
        assert f"REGION_CLEARANCE site=Square{digit} eye_cm=160.000" in log
        with Image.open(files[i]) as image:
            w,h=image.size
            assert (w,h)==(1280,720)
            # Central horizontal square projected on a plane through the surveyed foot.
            d=round(w/(6.4*math.tan(math.radians(float(eyes[i][5])/2))))
            print(files[i].name,"nominal metre",w//2-d,h//2-d,2*d,"px",x/100,y/100)
    observer=[]
    for p in files[-10:]:
        with Image.open(p) as im:
            observer.append(np.asarray(im.convert("L"),dtype=np.int16))
    print("36 s stationary, four-second mean absolute luma changes",np.abs(np.diff(observer,axis=0)).mean(axis=(1,2)).round(2))


if __name__=="__main__":
    if sys.argv[1]=="--route":
        print(route(sys.argv[2]))
    else:
        for name in sys.argv[2:]:
            inspect(Path(sys.argv[1]),name)

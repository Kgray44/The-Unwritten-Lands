"""Compare fixed rendered patches. Pixel counts include any occluders, shadows and wind."""
from pathlib import Path
import re
import sys

import numpy as np
from PIL import Image
from ForestWalk import walk
from Roam import audit, REMOTE


def measure(path):
    text=path.read_text(errors="replace")
    route=audit(path)
    visit=walk(path)
    assert visit["sites"]==list(REMOTE) and visit["digest"]=="845b1ddb"
    source=path.parents[1]/"Tests"/("BookRoute-"+path.stem)/"Saved/Screenshots/WindowsEditor"
    assert len(visit["views"])==36

    def patch(k,x,y,w,h):
        name=source/f"ScreenShot{k:05d}.png"
        assert list(visit["views"].values())[k-3]==name.as_uri()
        with Image.open(name) as image:
            return np.asarray(image.convert("RGB"),dtype=np.float32)[y:y+h,x:x+w]

    def luma(rgb):
        return rgb@np.array([.2126,.7152,.0722])

    # Crops fixed on the previous E view before inspecting the replacements.
    for label,k,x,y,w,h in (("near",7,492,85,88,150),("fork",14,299,178,80,48),("leader",14,480,171,66,68)):
        plane=luma(patch(k,x,y,w,h))
        print(label,"dark",int((plane<145).sum()),"edge",round(float(np.mean(abs(np.diff(plane,axis=1)))),3))
    for k,x,y,w,h in ((14,980,530,110,88),(19,44,55,771,627),(20,44,55,771,627)):
        r,g,b=patch(k,x,y,w,h).transpose(2,0,1)
        print(k,"green",int(((g>=r)&(g-b>14)).sum()))
    for k in (29,30,35,36):
        if k<31:
            print(k,"bank dark",int((patch(k,516,9,113,54).max(axis=2)<45).sum()))
        else:
            a=luma(patch(k,500,210,150,120))
            print(k,"divide mean, gradient x/y, 2nd diff x",*[round(float(np.mean(q)),3) for q in
                  (a,abs(np.diff(a,axis=1)),abs(np.diff(a,axis=0)),abs(np.diff(a,n=2,axis=1)))])
    grants=[]
    for code in ("CANOPY parents","REGROWTH proposed","COPSE proposed","FLOOR roots","SCARPS accepted"):
        value,=re.findall("WILDWOOD_"+code+r"=([^\r\n]+)",text)
        if code=="CANOPY parents":
            # The memory footprint of the owner can change independently
            # of its ordered population. Keep the complete snapshot.
            parent,size = re.fullmatch(r"(\d+ snapshot=[0-9a-f]{16}) bytes=(\d+)",value).groups()
            assert int(size)>0
            print("canopy bytes",size)
            grants.append(parent)
        else:
            grants.append(value.split(" work_ms")[0].split(" submit_ms")[0])
    return visit["poses"],route,grants


if __name__=="__main__":
    control=measure(Path(sys.argv[1]))
    for other in sys.argv[2:]:
        assert measure(Path(other))==control, "changed route, identity or grants"

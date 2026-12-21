"""Protect the original Highwood image, including silhouettes. Fixed reference masks."""
from pathlib import Path
import argparse
import re
import numpy as np
from PIL import Image
from ReadShelter import capture,matched,SHOTS


def photo(root,key,i):
    p=root/"Tests"/("BookRoute-Height179"+key)/"Saved/Screenshots/WindowsEditor"/f"ScreenShot{i:05d}.png"
    with Image.open(p) as im:
        assert im.size==(1600,900)
        return np.asarray(im.convert("RGB"),dtype=np.float32),np.asarray(im.convert("L"),dtype=np.float32)


def protection(target,ref):
    rgb,y=target
    old,z=ref
    # Original lit and black areas stay fixed for every test. Exclude mixed
    # boundaries from the colour measurement by using a 9x9 interior.
    from PIL import ImageFilter
    lit=np.asarray(Image.fromarray(z.astype('uint8')).filter(ImageFilter.MinFilter(9)))>=160
    shadow=np.asarray(Image.fromarray(z.astype('uint8')).filter(ImageFilter.MaxFilter(9)))<=12
    delta=rgb-old
    out=[round(float(y.mean()-z.mean()),2),int(lit.sum()),int(shadow.sum())]
    def metric(v):
        return round(float(v.mean()),2) if v.size else None
    def edge(x):
        return abs(x[:,5:]-x[:,:-5])
    deep=(edge(z)>50)
    out+=[metric((y-z)[lit]),metric(abs(delta[lit])),metric((y-z)[shadow]),
          metric((edge(y)-edge(z))[deep]),metric((delta[:,:,0]-delta[:,:,2])[lit])]
    return out


def adaptation(root,key):
    log=(root/"Evidence"/("Height179"+key+".log")).read_text(encoding="utf-8",errors="replace")
    adapt={int(a):list(map(float,(b,c,d,e,h))) for a,b,c,d,e,h in re.findall(
        r"WOOD_ADAPT f=(\d+) scene=([-\d.]+) stand=([\d.]+) goal=([\d.]+) amount=([\d.]+) gamma=([\d.]+) method=(?:0|8)\b",log)}
    if not adapt:
        return []
    assert all(f in adapt for f in range(942,2839,6))
    for f,(light,cover,goal,amount,gamma) in adapt.items():
        assert 0<=goal<=1 and 0<=amount<=1 and 1<=gamma<=1.2
        if cover<=.6:
            assert amount==0
    sun={int(f):float(v) for f,v in re.findall(r"WOOD_ADAPT f=(\d+) .*?backlight=([.\d]+)",log)}
    if sun:
        for f,weight in sun.items():
            if weight>=.99999:
                assert adapt[f][2]<.00002
        for f in [1338,2736]:
            assert sun[f]>.99 and adapt[f][3]<.005,("backlit view",key,f,adapt[f])
    for a,b in [(1086,1230),(1290,1340),(1520,1580),(2512,2640),(2690,2740)]:
        series=[v[3] for f,v in adapt.items() if a<=f<=b]
        print(key,a,b,"start/end/peak step",series[0],series[-1],round(max(abs(j-i) for i,j in zip(series,series[1:])),4))
    return [adapt[min(adapt,key=lambda k:abs(k-f))] for f in SHOTS]


if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("root",type=Path)
    cli.add_argument("keys",nargs="+")
    a=cli.parse_args()
    master=capture(a.root,"Height179Cache")[0]
    for key in a.keys:
        run=capture(a.root,"Height179"+key)[0]
        assert matched(master,run)
        curve=adaptation(a.root,key)
        print("key shot fullDelta litN darkN litDelta litAbsRGB darkDelta edgeDelta warmDelta amount")
        for i in (0,2,9,12,17,18,20,25):
            print(key,i,*protection(photo(a.root,key,i),photo(a.root,"Cache",i)),curve[i][3] if curve else "-")

"""Measure the warm/cool boundary in the forward Wildwood view at x=43.5 m.
This is a projected edge diagnostic. It includes silhouettes of trees and stones.
Use only on dry, clear forward shots with the same lighting and lens.
"""
from pathlib import Path
import sys
import numpy as np
from PIL import Image


def read(path):
    with Image.open(path) as image:
        assert image.size==(1280,720)
        return np.asarray(image.convert("RGB"),dtype=np.float32)


def boundary(rgb):
    strip=rgb[:350,715:1050]
    warm=strip[:,:,0]-strip[:,:,2]>22
    # Require a continuous warm run. Exclude edges clipped against the top.
    found=np.logical_and.reduce([warm[i:i+343] for i in range(7)])
    y=found.argmax(axis=0).astype(float)
    y[(y<2)|(~found.any(axis=0))]=np.nan
    d=np.abs(y[32:-32]-.5*(y[:-64]+y[64:]))
    if np.isfinite(d).sum()<130:
        return "clipped or occluded"
    return f"{np.isfinite(d).sum()} chords, mean deviation {np.nanmean(d):.2f} px p90 {np.nanpercentile(d,90):.2f} px"


def marks(rgb,reference):
    # Peak contrast-normalized correlation in the original six-disc region
    # within three pixels of each reference. A changed view invalidates it.
    match=[]
    for x,y in ((786,263),(859,289),(880,179),(1040,123),(1144,119),(1137,179)):
        box=reference[y-8:y+9,x-14:x+15]
        a=box-box.mean()
        field=rgb[y-11:y+12,x-17:x+18]
        windows=np.lib.stride_tricks.sliding_window_view(field,box.shape)
        b=windows-windows.mean(axis=(-1,-2),keepdims=True)
        match.append(((b*a).sum(axis=(-1,-2))/np.maximum(1,np.sqrt((a*a).sum()*(b*b).sum(axis=(-1,-2))))).max())
    return " ".join(f"{x:.2f}" for x in match)


def sample(path):
    rgb=read(path)
    r,g,b=rgb[320:376,1000:1063].transpose(2,0,1)
    gray=rgb@np.array([.2126,.7152,.0722],dtype=np.float32)
    print(Path(path).parents[3].name,boundary(rgb),"pink",((r>150)&(r-g>32)&(b>g)).sum())
    return gray


if __name__=="__main__":
    same=sys.argv[1]=="--same-view"
    paths=sys.argv[2:] if same else sys.argv[1:]
    control=sample(paths[0])
    for arg in paths[1:]:
        data=sample(arg)
        if same:
            print(marks(data,control))

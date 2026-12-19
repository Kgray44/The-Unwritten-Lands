"""Measure unchanged 114 Uplands editor-game walks without launching UE.

Usage: FaciesWalk.py <evidence-and-tests-root> <Fracture run> [<Facies run>]
Checks route inputs available in the logs. Inspect FOV, illumination, occluders,
motion and exposure separately. These are display values, not linear albedo.
"""
from pathlib import Path
import re
import sys

import numpy as np
from PIL import Image

# Fixed half-open rectangles, chosen on the control before authoring Facies.
# The estuary beach and the sky are context checks, not improvement targets.
CROPS = {
    "1d843395": {7:(1110,142,1220,270),11:(981,132,1065,253),12:(1110,158,1230,271)},
    "bf9257ba": {7:(1231,209,1275,234),11:(580,450,678,472),12:(573,444,684,470)},
    "88e632a1": {7:(1150,134,1240,190),11:(1120,160,1248,287),12:(1200,186,1274,271)},
}
SKY = (614,33,673,91)


def inputs(log,material):
    def single(pattern):
        found = re.findall(pattern,log)
        if len(found)!=1:
            raise ValueError(f"Expected one match for {pattern}")
        return found[0]

    digest = single(r"VALLEY_READY recipe=8 available=1 producer=54530104 digest=([a-f0-9]{8})")
    if digest not in CROPS or single(r"VERDANT_SURFACES rock=MI_Gneiss soil=(\w+)")!=material:
        raise ValueError("Wrong surface or unknown Uplands walk")
    count,faces,n,stream = single(r"VALLEY_MESH points=(\d+) faces=(\d+) fields=1 sampled=(\d+) stream=(\d+)")
    if n!=count:
        raise ValueError("Missing vertex fields")
    stand = single(r"ARBOR V02 READY control=0 total=(\d+) digest="+digest+r" wind=([\d.,-]+) wet=([\d.]+)")
    poses = []
    for shot in CROPS[digest]:
        frame = single(r'\[\s*(\d+)\]LogCore: Display: Tracing Screenshot "ScreenShot'+
                       f'{shot:05d}'+r'" taken with size: 1280 x 720')
        poses.append(single(r"\[\s*"+frame+r"\]LogCharacterMovement: [^\n]+ FindFloor: [^\n]+"
                            r" at location X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)"))
    return digest,count,faces,stream,stand,poses


def measure(path,rect):
    with Image.open(path) as image:
        if image.size!=(1280,720):
            raise ValueError("Unexpected image dimensions")
        rgb = np.asarray(image)[:,:,:3].astype(float)
    def y(region):
        l,t,r,b = region
        return rgb[t:b,l:r]@[.2126,.7152,.0722]
    patch = y(rect)
    return np.array([np.median(patch),patch.std(),np.abs(np.diff(patch,axis=1)).mean(),
                     np.median(y(SKY))])


def study(root,runs):
    if len(runs) not in (1,2):
        raise ValueError("Supply one Fracture control and optionally one Facies walk")
    keys = [inputs((root/"Evidence"/(name+".log")).read_text(encoding="utf-8",errors="replace"),mat)
            for name,mat in zip(runs,("MI_Fracture","MI_Facies"))]
    if keys[0]!=keys[-1]:
        raise ValueError("Unmatched terrain, stand, wind, wetness or player positions")
    digest = keys[0][0]
    print(digest,"display Y median, std, mean horizontal one-pixel delta, sky median")
    for shot,rect in CROPS[digest].items():
        print(shot,rect)
        for name in runs:
            path = root/"Tests"/name/"Saved/Screenshots/WindowsEditor"/f"ScreenShot{shot:05d}.png"
            print(name,measure(path,rect).round(3))


if __name__=="__main__":
    study(Path(sys.argv[1]),sys.argv[2:])

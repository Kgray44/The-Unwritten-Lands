"""Compare the locked daylight captures from ForestLight. No inference about motion or cost."""
import argparse
from pathlib import Path
import re
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import ForestColumn


def capture(root, name):
    log = root/"Evidence"/(name+".log")
    with log.open(errors="replace") as lines:
        column = ForestColumn.capture(lines, 1321, 1369)
    rows = {}
    frames = []
    with log.open(errors="replace") as lines:
        for line in lines:
            shot = re.search(r'CsvExecCommand : Shot" \[Frame (\d+)\]', line)
            if shot:
                frames.append(int(shot[1]))
            view = re.search(r"RAD_VIEW f=(\d+) (.*)", line)
            if view and int(view[1]) in (1091,1341,1389,1441):
                values = dict(re.findall(r"(\w+)=(\S+)",view[2]))
                rows[int(view[1])-1] = tuple(values[k] for k in
                    "primary secondary output fov aa jitter cut blur hdr exposure".split())
    paths = sorted((root/"Tests"/("BookRoute-"+name)/"Saved/Screenshots").rglob("ScreenShot*.png"))
    if (len(paths)!=len(frames) or len(set(frames))!=len(frames) or
            len(rows)!=4 or not rows.keys() <= set(frames)):
        raise ValueError("Incomplete shutter sequence")
    for sample in column.values():
        if sample["METER"]["low"]!="-4" or sample["METER"]["high"]!="-4":
            raise ValueError("EV100 must be locked to -4")
    for view in rows.values():
        if abs(float(view[-1])-22.627417)>.00001:
            raise ValueError("Exposure at shutter")
    return column,rows,dict(zip(frames,paths))


def read(path):
    with Image.open(path) as photo:
        if photo.size!=(1600,900):
            raise ValueError("Expected 1600 by 900")
        rgb = np.asarray(photo.convert("RGB"), dtype=np.float32)
    return rgb @ np.array([.2126,.7152,.0722], dtype=np.float32)


def report(root, control, others):
    base,views,files = capture(root,control)
    source = {f:read(files[f]) for f in views}
    for name in others:
        column,rows,photos = capture(root,name)
        if rows!=views or list(files)!=list(photos):
            raise ValueError("Different view, shutter or display settings")
        matched = list(ForestColumn.compare(base,column))
        b = matched[1][-1]
        print(name,"volume",b["configured"],"scatter",b["scale"][2],
              "cloud",b["strength"],"highlight",b["highlight"])
        for frame,reference in source.items():
            image = read(photos[frame])
            diff = np.abs(image-reference)
            print(frame, "mean_abs",round(float(diff.mean()),3),
                  "fraction_gt_5",round(float((diff>5).mean()),4))


if __name__=="__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("root",type=Path)
    p.add_argument("control")
    p.add_argument("comparisons",nargs="+")
    args=p.parse_args()
    report(args.root,args.control,args.comparisons)

"""Check matched Iris and Ash takes at the tips under the jaw.

Run from the checkout with the two EmbodimentReel logs, in that order.
Fixed rectangles include some background, skin and rain. These samples
describe the rendered image. They cannot isolate individual hair motion.
"""
from pathlib import Path
import argparse

from PIL import Image
import numpy as np

from EmbodimentGlare import reel


WINDOWS = (
    ("rain left", range(151,160), (350,348,434,406)),
    ("rain right", range(151,160), (599,341,682,398)),
    ("returning sun", range(251,264), (492,268,556,326)),
)


def measure(paths, frames, box):
    samples = []
    for i in frames:
        with Image.open(paths[i]) as raw:
            if raw.size != (1014,550):
                raise ValueError("Require original 1014 x 550 frames")
            x0,y0,x1,y1 = box
            rgb = np.asarray(raw)[y0:y1,x0:x1,:3].astype(np.float32)
            samples.append(rgb @ np.array([.2126,.7152,.0722],dtype=np.float32))
    luma = np.stack(samples)
    # Darks are a proxy for the unlit hair silhouette. Count only transitions
    # that cross the threshold and have enough contrast to be visible.
    dark = luma < 52.
    edges = (dark[:,:,1:] != dark[:,:,:-1]) & (np.abs(np.diff(luma,axis=2)) >= 12.)
    step = np.abs(np.diff(luma,axis=0)).mean(axis=(1,2))
    return tuple(round(float(v),3) for v in (
        np.median(dark.mean(axis=(1,2)))*100.,
        np.median(edges.sum(axis=2).mean(axis=1)),
        np.median(step), np.max(step)))


def compare(earlier, candidate):
    a,b = reel(earlier),reel(candidate)
    if (a[0],b[0]) != ("M_IrisFace Rowan","M_IrisFace Ash") or a[2]!=b[2] or set(a[1])&set(b[1]):
        raise ValueError("Expected distinct Rowan and Ash reels with matched Iris finish, lens, drift and moisture")
    print("dark area %, edges per row, median/peak mean absolute luma step")
    for name,indices,box in WINDOWS:
        print(name,measure(a[1],indices,box),measure(b[1],indices,box))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before",type=Path)
    parser.add_argument("after",type=Path)
    args = parser.parse_args()
    compare(args.before,args.after)

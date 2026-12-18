"""Confirm the actual on-screen review matches the saved composition at reduced resolution."""
import argparse
from pathlib import Path
import re

import numpy as np
from PIL import Image

from AuditFieldWalk import evidence, png_size


def tiles(file, area):
    with Image.open(file) as image:
        pixels = np.asarray(image.convert("RGB"),dtype=np.float32)/255.
    x,y,w,h = area
    # Use means of interior tiles, excluding boundaries, to tolerate filtering.
    assert x>=0 and y>=0 and w>64 and h>48 and x+w<=pixels.shape[1]+1 and y+h<=pixels.shape[0]+1
    rows,cols = np.linspace(y,y+h,13).round().astype(int),np.linspace(x,x+w,21).round().astype(int)
    return np.array([pixels[t:b,l:r].mean(axis=(0,1)) for t,b in zip(rows,rows[1:])
                     for l,r in zip(cols,cols[1:])])


def verify(text,folder):
    prints = evidence(text,folder)
    assert "FIELD_SURVEY PASS" in text and len(prints)==8
    original = prints[2][0]
    segment = text.split("FIELD_REVIEW verified=",1)[1].split("FIELD_REVIEW closed",1)[0]
    name, = re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size:',segment)
    observed = folder/(name+".png")
    assert observed not in [row[0] for row in prints] and not observed.is_symlink()
    assert observed.stat().st_size<=32*1024**2 and observed.resolve().parent==folder.resolve()
    width,height = png_size(original)
    assert width*height<=9*1024**2 and png_size(observed)==(width,height)
    native = tiles(original,(0,0,width,height))
    # The survey uses a default local UI scale, 100%. Check both position and content.
    offset = min(width/580.,max(.85,min(2.,height/800.)))*9.
    actual = tiles(observed,(.14*width,.14*height-offset,.72*width,.72*height))
    error = np.abs(actual-native).mean()
    corr = np.corrcoef(native.mean(axis=1),actual.mean(axis=1))[0,1]
    print(original.name,observed.name,"tile mean absolute error",error,"mean RGB correlation",corr)
    assert error<.055 and corr>.94
    print("PASS composition of the verified local photograph in the finder")


if __name__=="__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("log",type=Path)
    p.add_argument("folder",type=Path)
    args = p.parse_args()
    verify(args.log.read_text(encoding="utf-8-sig",errors="replace"),args.folder)

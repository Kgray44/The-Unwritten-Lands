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


def switches(segment,detail):
    # A single open review must keep one snapshot across both toggles.
    size=re.match(r"(\d+)x(\d+)",segment)
    assert size and segment.count("FIELD_AID prepared=")==1
    w,h=map(int,size.groups())
    assert 0<w<=640 and 0<h<=640
    total,token=re.search(r"FIELD_AID prepared=(\d+) id=(\d+)",segment).groups()
    assert int(total)==w*h*4
    states=re.findall(r"FIELD_AID selected=(\d) detail=(\d) id=(\d+)",segment)
    assert states==[("1","0",token),("0",str(int(detail)),token)]
    assert "FIELD_REVIEW verified=" not in segment and "FIELD_REVIEW closed" not in segment
    return segment.split("FIELD_AID selected=")


def verify(text,folder):
    prints = evidence(text,folder)
    assert "FIELD_SURVEY PASS" in text and len(prints)==8
    verify_preview(text,folder,[photo[0] for photo in prints],prints[2][0])


def verify_preview(text,folder,files,original):
    assert original in files
    segment = text.split("FIELD_REVIEW verified=",1)[1].split("FIELD_REVIEW closed",1)[0]
    cached="-FieldMarks" in text and "FIELD_AID prepared=" in text
    current=switches(segment,False) if cached else [segment]
    name, = re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size:',current[0])
    observed = folder/(name+".png")
    assert observed not in files and not observed.is_symlink()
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
    if "-FieldMarks" not in text:
        return
    views = current if cached else text.split("FIELD_REVIEW verified=")[1:4]
    assert len(views)==3
    def crop(view):
        part = view.split("FIELD_REVIEW closed",1)[0]
        leaf, = re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size:',part)
        path = folder/(leaf+".png")
        assert not path.is_symlink() and path.resolve().parent==folder.resolve()
        assert path.stat().st_size<=32*1024**2 and png_size(path)==(width,height)
        left,top = round(.14*width),round(.14*height-offset)
        with Image.open(path) as im:
            return np.asarray(im.convert("RGB"),dtype=np.int16)[top:top+round(.72*height),left:left+round(.72*width)]
    plain,marked,restored = map(crop,views)
    assert np.abs(plain-restored).mean()<1.
    verify_marks(original,plain,marked,segment if cached else text,views[0] if cached else views[1])


def verify_marks(original,plain,marked,log,header):
    width,height=png_size(original)
    w,h = map(int,header.splitlines()[0].split("x"))
    assert 0<w<=640 and 0<h<=640
    row, = re.findall(r"FIELD_MARKS edges=(\d+) highlights=(\d+)",log)
    edges,highlights = map(int,row)
    with Image.open(original) as im:
        yy,xx = np.where(np.asarray(im.convert("RGB")).max(axis=2)==255)
    cells = set(zip(xx*w//width,yy*h//height))
    assert len(cells)==highlights and 0<edges<=w*h-highlights
    red,green,blue = marked.transpose(2,0,1)
    changed = np.abs(plain-marked).max(axis=2)>35
    cyan = changed & (blue-red>40) & (green-red>40)
    assert cyan.sum()>edges*.1
    # Compare to the displayed plain image, allowing for texture filtering
    # and a small change of sampling position on the preview quad.
    luma = plain @ np.array([.2126,.7152,.0722])
    patch = np.lib.stride_tricks.sliding_window_view(np.pad(luma,2,mode="edge"),(5,5))
    variation = np.ptp(patch,axis=(-2,-1))
    assert np.mean(variation[cyan]>=32)>.8, "Strong-edge marks over flat regions"
    def near_peak(x,y):
        col = round((x+.5)*marked.shape[1]/w)
        line = round((y+.5)*marked.shape[0]/h)
        area = np.s_[max(0,line-2):line+3,max(0,col-2):col+3]
        return np.any(changed[area] & (red[area]-green[area]>30) & (red[area]-blue[area]>30))
    matched = sum(near_peak(x,y) for x,y in cells)
    print("Peak cells visible",matched,"of",highlights,"strong edge cells",edges)
    if highlights:
        assert matched>=.8*highlights
        print("PASS source peak locations")
    else:
        assert not np.any(changed & (red-green>30) & (red-blue>30))
        print("PASS no false red warning. Positive highlight placement NOT RUN on this source.")
    print("PASS visible edge aid and clear return to preview")


if __name__=="__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("log",type=Path)
    p.add_argument("folder",type=Path)
    args = p.parse_args()
    verify(args.log.read_text(encoding="utf-8-sig",errors="replace"),args.folder)

"""Cross-check UE shutter statistics against actual local PNG files."""
import argparse
from pathlib import Path
import re
import numpy as np
from PIL import Image

from AuditFieldWalk import evidence


def stats(path):
    with Image.open(path) as image:
        assert image.width*image.height<=9*1024**2
        rgb = np.asarray(image.convert("RGB"))
    # Integer rounding is part of the photo output convention.
    luma = (rgb @ np.array([2126,7152,722],dtype=np.uint32)+5000)//10000
    bins = np.bincount((luma//4).ravel().astype(np.int32),minlength=64)
    return int(bins.sum()),int((rgb.max(axis=2)==255).sum()),int(bins.max())


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    parser.add_argument("folder",type=Path)
    args = parser.parse_args()
    source = args.log.read_text(encoding="utf-8-sig",errors="replace")
    prints = evidence(source,args.folder)
    recorded = re.findall(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",source)
    assert len(prints)==len(recorded)==source.count("FIELD_NOTE matched=1 staleRejected=1")
    for (path,_,_),values in zip(prints,recorded):
        expected = tuple(map(int,values))
        actual = stats(path)
        assert expected==actual,(path.name,expected,actual)
        print(path.name,*actual)
    print("PASS output luma counts, max-channel pixels and note identity checks")

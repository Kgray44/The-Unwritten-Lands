"""Check the six private captures produced by PackagedWalk -PhotoReview."""
from pathlib import Path
import sys

import numpy as np
from PIL import Image

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Equipment/Tests"))
from CheckFieldReview import tiles


def compare(reference,observed,a,b):
    error=np.abs(observed-reference).mean()
    corr=np.corrcoef(reference.mean(axis=1),observed.mean(axis=1))[0,1]
    print(f"Review mean tile error {error:.5f}, correlation {corr:.5f}")
    assert error<.055 and corr>.94
    changed=np.abs(a-b).max(axis=2)>35
    r,g,blue=b.transpose(2,0,1)
    cyan=changed & (blue-r>40) & (g-r>40)
    assert cyan.sum()>100, "Missing detail overlay"
    # A different frame with cyan scenery is not a focus aid. Require the
    # highlights to correspond to high-contrast edges in the plain print.
    luma=a @ np.array([.2126,.7152,.0722])
    patch=np.lib.stride_tricks.sliding_window_view(np.pad(luma,2,mode="edge"),(5,5))
    assert np.mean(np.ptp(patch[cyan],axis=(-2,-1))>=32)>.8, "Marks outside edges"
    print(f"PASS photograph matched and {cyan.sum()} cyan detail pixels appeared")


def review(folder):
    paths=sorted(folder.glob("ScreenShot*.png"), key=lambda p:int(p.stem[10:]))
    assert len(paths)==6
    for path in paths:
        assert not path.is_symlink() and path.resolve().parent==folder.resolve()
        with Image.open(path) as im:
            assert im.size==(1280,720)
    _,_,photo,plain,marked,_=paths
    def pixels(path):
        with Image.open(path) as im:
            return np.asarray(im.convert("RGB").crop((180,94,1100,610)),dtype=np.int16)
    # Finder frame at 72% height with a 9 × .9 px offset at default UI scale.
    compare(tiles(photo,(0,0,1280,720)),tiles(plain,(179.2,92.7,921.6,518.4)),
            pixels(plain),pixels(marked))


if __name__=="__main__":
    review(Path(sys.argv[1]))

"""Compare distant cove silhouette contrast in two fixed, time-matched PIE runs.
This measurement is restricted to the reviewed Windward view, not an FPS or
quality score. Inspect the clips for trails and animation separately.
"""
from pathlib import Path
import re
import sys
import numpy as np
from PIL import Image


def shots(filename):
    log=Path(filename).read_text(encoding="utf-8",errors="replace")
    prefix,=re.findall(r"WILDS_CLIP prefix=(Wilds\d+)",log)
    root=Path(__file__).resolve().parents[2]/"Saved"/"Screenshots"
    result={}
    for line in log.splitlines():
        if "WILDS_SHOT gull " not in line:
            continue
        # Ignore Python object addresses. Reject camera, weather or clock drift.
        pose=tuple(float(n) for n in re.findall(
            r"(?:t=|rain=|sun=|fov=|x: |y: |z: |pitch: |yaw: |roll: )(-?\d+\.?\d*)",line))
        assert len(pose)==10 and abs(pose[3]-64.)<.01 and abs(pose[4]-9715.808)<.01
        i=int(re.search(r" frame=(\d+)",line)[1])
        path,=root.glob(f"*/{prefix}-gull-{i:04d}.png")
        result[i]=(pose,path)
    assert len(result)==48
    return result


def contrast(path):
    with Image.open(path) as pic:
        assert pic.size==(1280,720)
        image=np.asarray(pic)[100:495,310:1270,:3].astype(np.float32)
    # Sky only. Use the local difference from two samples 9 px either side.
    gray=(image[:,:,0]+2*image[:,:,1]+image[:,:,2])*.25
    residual=.5*(gray[:,:-18]+gray[:,18:])-gray[:,9:-9]
    mask=residual>20.
    # Count dark pixels and the subset with at least two adjacent dark pixels.
    n=sum(mask[j:j+mask.shape[0]-2,i:i+mask.shape[1]-2].astype(np.uint8)
          for i in range(3) for j in range(3) if (i,j)!=(1,1))
    return int(mask.sum()),int((mask[1:-1,1:-1] & (n>=2)).sum())


if __name__=="__main__":
    baseline=shots(sys.argv[1])
    for name in sys.argv[1:]:
        other=shots(name)
        assert baseline.keys()==other.keys()
        for i,(pose,_) in baseline.items():
            assert np.allclose(pose,other[i][0],rtol=0.,atol=.002),(i,pose,other[i][0])
        data=np.asarray([contrast(path) for _,path in other.values()])
        print(name,"48 matched frames, median dark pixels and supported subset",np.median(data,axis=0),
              "frames without a supported dark pixel",int((data[:,1]==0).sum()))

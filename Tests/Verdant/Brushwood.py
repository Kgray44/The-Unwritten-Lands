"""Compare the four registered young-tree groups and a fixed fir through wind changes.

Use the 900/1040/1180/1320 standing cameras, shots +64/+99. Gust runs
keep the first camera, step Y twice and capture 18 nine-frame samples in
each phase. Numbers describe the selected gameplay views only.
"""
import csv
from pathlib import Path
import re
import sys

import numpy as np
from PIL import Image

from Nursery import MESHES, Package, check_visit

FULL = tuple("SM_Brushwood_"+s.split("_",2)[2] for s in MESHES)


def load(root, place, tag, full, sway, gust):
    key = f"118-{place}Walk{tag}"
    log = (root/"Evidence"/(key+".log")).read_text(errors="replace")
    assert "LogExit: Exiting." in log and not re.search(
        r"Fatal error|: Error:|Ensure condition|REGION_REJECT|Failed to compile Material",log)
    assert log.count("VALLEY_GENESIS recipe=8")==1
    assert Package.brush_ready(log) and Package.moving_boughs(log)
    check_visit(log,place)
    assert re.findall(r"WOODLAND_BRUSHWOOD (.+)",log)==(["active=1 groups=4"] if full else [])
    assert re.findall(r"UNDERBRUSH_SWAY (.+)",log)==(["active=1"] if sway else [])
    rows = re.findall(r"REGION_PLANT mesh=(\w+) displayed=(\d+) rank=([\da-f]+)",log)
    count = 1 if gust else 4
    assert len(rows)==count
    assert [r[0] for r in rows]==list((FULL if full else MESHES)[:count])
    assert [int(r[1]) for r in rows]==list(Package.NURSERY[place][1:1+count])
    sites = re.findall(r"REGION_SITE name=.+",log)
    assert len(sites)==count
    shots = [int(f) for f in re.findall(r'CsvExecCommand : Shot" \[Frame (\d+)\]',log)]
    if gust:
        assert re.findall(r"GENESIS_WIND rising=(\d)",log)==["1","0"]
        expected = [t+k*9 for t in (972,2196,2850) for k in range(18)]
        for t,v in ((41,6.3),(92,13.3),(119,6.3)):
            assert re.search(rf"WILDS_VIEW clock={t}\.\d+ sun=[\d.]+ wind={v:.1f} ",log)
    else:
        expected = [t+k for t in (900,1040,1180,1320) for k in (64,99)]
    assert shots==[820]+expected,shots
    saved = root/"Tests"/("BookRoute-"+key)/"Saved"
    return (sites,[r[1:] for r in rows]),saved


def pixels(saved,i):
    with Image.open(saved/f"Screenshots/WindowsEditor/ScreenShot{i:05d}.png") as im:
        assert im.size==(1280,720)
        return np.asarray(im.convert("RGB"),dtype=np.int16)


def cost(saved):
    path, = (saved/"Profiling/CSV").glob("*.csv")
    with path.open(errors="replace") as f:
        rows = csv.reader(f)
        header = next(rows)
        indices = [header.index(k) for k in ("FrameTime","GPUTime")]
        windows = []
        for i,row in enumerate(rows):
            if i>=1380:
                break
            if any(t+20<=i<t+60 for t in (900,1040,1180,1320)):
                windows.append([float(row[j]) for j in indices])
    assert len(windows)==160
    return np.asarray(windows)


def compare(root, place, left, right):
    first,a = load(root,place,left,False,False,False)
    second,b = load(root,place,right,True,False,False)
    assert first==second
    print(place,"same four ranked plants, population and eyes PASS")
    touch = []
    for start in (4,6,8,10):
        changes = []
        for i in (start,start+1):
            before,after = (pixels(p,i) for p in (a,b))
            changes.append(after[245:480,560:720]-before[245:480,560:720])
            if place=="Wildwood" and start==4:
                print("Fir upper silhouette pixels",*[int((p[235:349,550:710,2]<150).sum()) for p in (before,after)])
        # Persistent change in a single channel and direction across both holds.
        one,two = changes
        touch.append(100*np.any(((one>=12)&(two>=12))|((one<=-12)&(two<=-12)),axis=2).mean())
    print("Central crop persistent difference %",np.round(touch,2))
    for saved in (a,b):
        times = cost(saved)
        print("Frame and GPU median/p95 ms",np.round(np.percentile(times,[50,95],axis=0),2).tolist())


def gusts(root,left,right):
    first,a = load(root,"Wildwood",left,True,False,True)
    second,b = load(root,"Wildwood",right,True,True,True)
    assert first==second and first[1][0][1]=="fc31ae0e"
    for label,saved in ((left,a),(right,b)):
        for phase in range(3):
            centers = []
            for i in range(4+phase*18,22+phase*18):
                rgb = pixels(saved,i)
                y,x = np.where(rgb[230:349,530:740,2]<150)
                assert x.size>500 and x.min()>0 and x.max()<209 and y.min()>0,(label,i,len(x))
                centers.append(530+x.mean())
            print(label,phase,"upper crown centroid min/max/span px",np.round(
                [min(centers),max(centers),np.ptp(centers)],2))


if __name__=="__main__":
    root = Path(sys.argv[1])
    if sys.argv[2]=="gust":
        gusts(root,*sys.argv[3:5])
    else:
        for place in sys.argv[4:] or Package.NURSERY:
            compare(root,place,*sys.argv[2:4])

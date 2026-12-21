"""Read genuine Highwood SDR round trips. All pixel metrics are display codes, not lux."""
import argparse
import csv
import re
from pathlib import Path
from statistics import median, quantiles
from PIL import Image, ImageStat

SHOTS = [950,973,997,1021,1050,1086,1110,1158,1230,1340,1450,1492,1580,
         1620,1650,1680,1730,1820,1920,2020,2280,2370,2440,2512,2640,2740,2840]
REGION = (80,380,1520,837)


def pixels(path):
    with Image.open(path) as image:
        assert image.size == (1600,900)
        crop = image.convert("L").crop(REGION)
        hist = crop.histogram()
        stat = ImageStat.Stat(crop)
        return [round(stat.mean[0],2), round(stat.stddev[0],2),
                round(100*sum(hist[:10])/sum(hist),3), round(100*sum(hist[235:])/sum(hist),3)]


def perf(folder):
    file, = (folder / "Profiling/CSV").glob("*.csv")
    with file.open(encoding="utf-8-sig") as stream:
        rows = list(csv.DictReader(stream))[:-2]
    offset = next(i for i,r in enumerate(rows) if "Input.+key W" in r["EVENTS"]) - 951
    events = [i for i,r in enumerate(rows) if "Shot" in r["EVENTS"] or "Input." in r["EVENTS"]]
    subset = [r for i,r in enumerate(rows) if all(abs(i-j)>3 for j in events)
              and (957<=i-offset<1080 or 1592<=i-offset<1715 or 2382<=i-offset<2505)]
    assert len(subset)>250
    times = [float(r["FrameTime"]) for r in subset]
    return [len(times),round(median(times),2),round(quantiles(times,n=20)[18],2),
            round(median(float(r["GPUTime"]) for r in subset),2),
            median(float(r["RHI/DrawCalls"]) for r in subset)]


def capture(root, name):
    assert re.fullmatch("Height[A-Za-z0-9]+",name)
    text = (root/"Evidence"/(name+".log")).read_text(errors="replace")
    folder = root/"Tests"/("BookRoute-"+name)/"Saved"
    images = sorted((folder/"Screenshots/WindowsEditor").glob("ScreenShot*.png"))
    assert "LogExit: Exiting" in text and not re.search(r"Ensure condition failed|Fatal error|: Error:",text)
    assert "GENESIS_LIGHT evening=1" in text
    assert "HIGHWOOD_READY revision=1 tops=3608 base=8594" in text
    assert "WOODLAND_SEATS total=8922 missing=0" in text
    trees = re.findall(r"(?:AGE_ROW arm=5|HIGHWOOD_ROW) .*",text)
    assert len(trees)==8922+3608
    aims = re.findall(r"LIFT_AIM pos=(.*)",text)
    assert len(aims)==9 and "X=0.000" in aims[0] and "X=-2299." in aims[1] and "X=0.000" in aims[4]
    assert len(images)==len(SHOTS)
    lens = [line for line in text.splitlines() if "RAD_LENS f=" in line and
            940<=int(line.split("RAD_LENS f=")[1].split()[0])<=2850]
    assert len(lens)>65 and all("highlight=0.60000 threshold=0.15000 amount=0.75000" in line for line in lens)
    views = {int(f):(float(ev),float(lum)) for f,ev,lum in re.findall(
        r"RAD_VIEW f=(\d+) .*?primary=0,0,1600,900 .*?exposure=([.\d]+) luminance=([.\d]+) hdr=0 ",text)}
    assert all(i in views for i in range(940,2841))
    data = [(f,*views[f],*pixels(image)) for f,image in zip(SHOTS,images)]
    return (trees,aims,[s.split("RAD_LENS ")[1] for s in lens]), data, views, perf(folder)


def matched(a,b):
    # Walking has sub-millimetre bob variation. Require identical trees, stops,
    # frame stamps and optical settings. Bound every sampled eye and direction.
    if a[:2]!=b[:2] or len(a[2])!=len(b[2]):
        return False
    for x,y in zip(a[2],b[2]):
        if x==y:
            continue
        def pose(line):
            f,eye,aim,post=line.split(" ",3)
            return (f,post),list(map(float,eye[4:].split(",")+aim[4:].split(",")))
        (p,u),(q,v)=pose(x),pose(y)
        if p!=q or any(not abs(i-j)<=e for i,j,e in zip(u,v,[.02,.02,.02,.005,.005],strict=True)):
            return False
    return True


def compare(root, names):
    samples = [capture(root,n) for n in names]
    for sample in samples[1:]:
        assert matched(sample[0],samples[0][0]), "Tree, lens or route drift"
    a,d = samples[0][1],samples[-1][1]
    for i in (0,17,18,19,20,21):
        assert abs(a[i][3]-d[i][3]) < 5, ("clearing",i)
    for i in (8,9,10,11,24,25,26):
        assert a[i][3]-d[i][3]>15 and d[i][5]<1, ("shade",i)
    for name,(_,data,views,times) in zip(names,samples):
        print(name,"frames/median/p95/gpu/draws",times)
        print("frame,exposure,scene,mean,sd,<10%,>=235%")
        for row in data:
            print(*row,sep=",")
        for start,end in [(1086,1230),(2512,2640)]:
            levels=[views[i][0] for i in range(start,end+1)]
            print("hold",start,end,"range",min(levels),max(levels))


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("root",type=Path)
    parser.add_argument("names",nargs="+")
    args=parser.parse_args()
    compare(args.root,args.names)

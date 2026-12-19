"""Review the held Duff comparison at 490d17ed. No image rewrites or UE use."""
import argparse
import csv
import json
from pathlib import Path
import re

import numpy as np
from PIL import Image

from Evidence import PAGE

JOBS = "118-WildwoodWalkDuff"
SITES = ("NeedleFloor","LeafFloor","Grove","Margin","Pool","Crag","Shore")
CASES = (
    ("Drumlins","AC","845b1ddb","6911f098e9386a2b","f369b846551a948a"),
    ("Corries","BD","996ef6ce","b87cdc07da1d1bcb","620447cf45bbd9c4"),
)
NOTES = (
    ("Sunlit grass stays bright. Compare the shadowed needles and moss.",
     "The earth changes little beneath the spruce. Exposed roots still end abruptly."),
    ("The pale birch trunk and blunt root joins persist. Look beyond the cast shadow.",
     "The dense gravel gives way to finer leaf fragments and soil. The centre still looks soft."),
    ("Moss and overlapping twigs replace much of the gold thatch. Watch the pale stones.",
     "The diagonal run of moss and twigs breaks up the yellow ground."),
    ("Pale sunlit grass and blown-looking soil remain behind the blades.",
     "The dry meadow remains straw-coloured."),
    ("Compare the dry bank on the lower right. The angled white reflection on the left persists.",
     "The water wedge and bright wet gravel persist. The paired stones remain in place."),
    ("Parallel scratches and three flat pale shapes near the top persist.",
     "The sunlit strip and dark seams persist."),
    ("Bright reflection and soft sand persist.",
     "Compare the rippled sand and isolated dark object to the right."),
)


def trace(path):
    file, = path.glob("*.csv")
    with file.open(encoding="utf-8-sig",newline="") as f:
        data = list(csv.reader(f))
    meta = dict(zip(data[-1][::2],data[-1][1::2]))
    device = tuple(meta["["+key+"]"] for key in
                   ("deviceprofile","engineversion","rhiname","rhifeaturelevel","gpu","gpudriver","config"))
    columns = [data[0].index(key) for key in ("GPUTime","FrameTime")]
    shots = [i for i,row in enumerate(data) if "CsvExecCommand : Shot##" in row[0]]
    assert len(shots)==32 and data[-2][:len(data[0])]==data[0]
    windows = []
    for j,site in enumerate(SITES):
        n = 16+2*j
        start = shots[n]
        assert shots[n+1]==start+14 and "Genesis.BookRoute "+site+"##" in data[start-63][0]
        window = data[start-42:start-2]
        assert len(window)==40 and all(not row[0] for row in window)
        windows.append([[float(row[i]) for i in columns] for row in window])
    samples = np.array(windows)
    assert (samples>0.).all() and np.isfinite(samples).all()
    print(file.name,device)
    print("GPU and frame p50/p95 ms",np.round(np.percentile(samples,[50,95],axis=(0,1)).T,3).tolist())
    return (device,shots),samples


def identity(log):
    flags, = re.findall("Command Line: (.+)",log)
    common = [f for f in flags.split() if not f.startswith(("-UserDir=","-ABSLOG=")) and
              f not in ("-WildwoodDrift","-WildwoodMulch")]
    keys = ("REGION_EYE","REGION_SITE","REGION_DUFF","WILDWOOD_ART","WILDWOOD_DISPLAY",
            "WILDWOOD_CROWNS","WILDWOOD_FORM","WILDWOOD_CANOPY","WILDWOOD_FLOOR","VALLEY_READY")
    fields = [re.findall(k+" (.+)",log) for k in keys]
    assert all(fields)
    for pattern in (r"WILDWOOD_FOREST (.+?) placement_ms",r"WILDWOOD_SCARPS (.+?) submit_ms",
                    r"VALLEY_MESH (.+?) field_ms"):
        value, = re.findall(pattern,log)
        fields.append(value)
    return common,fields


def read(root,job,kind,digest,trees,canopy):
    log = (root/"Evidence"/(job+".log")).read_text(errors="replace")
    assert "VERDANT_SURFACES rock=MI_Gneiss soil=MI_"+kind in log
    assert re.search(r"WILDWOOD_FOREST digest="+digest+r" .* ids="+trees+" ",log)
    assert "WILDWOOD_LITTER building=1 digest="+digest+" snapshot="+canopy in log
    bound = log.index("WILDWOOD_LITTER bound=1")
    flags, = re.findall("Command Line: (.+)",log)
    for flag in ("-WildwoodDrift","-WildwoodMulch"):
        assert (flag in flags.split())==(kind=="Mulch")
    base = root/"Tests"/("BookRoute-"+job)/"Saved"
    timing,samples = trace(base/"Profiling/CSV")
    refs = []
    for j,name in enumerate(SITES):
        hit, = re.finditer("REGION_SITE name="+name+" digest="+digest+" .+",log)
        block = log[hit.end():].split("REGION_SITE ",1)[0]
        assert hit.start()>bound and "REGION_EYE digest="+digest+" detached=1" in block
        shots = re.findall(r'Tracing Screenshot "ScreenShot(\d+)" taken with size: 1280 x 720',block)
        assert list(map(int,shots[:2]))==[16+2*j,17+2*j]
        refs.append([base/"Screenshots/WindowsEditor"/("ScreenShot"+n+".png") for n in shots[:2]])
    return (identity(log),timing),samples,refs


def pixels(path):
    with Image.open(path) as im:
        assert im.size==(1280,720) and im.format=="PNG"
        return np.asarray(im,dtype=np.int16)[:,:,:3]


def measure(name,a,b):
    # Signed differences must agree in both holds in at least one channel.
    # The repeat column includes motion, changing shadows and temporal noise.
    first,second = b[0]-a[0],b[1]-a[1]
    persistent = ((first>=12)&(second>=12))|((first<=-12)&(second<=-12))
    repeat = np.maximum(abs(a[1]-a[0]),abs(b[1]-b[0]))
    print(name,"persistent / within-run >=12 percent",np.round(
          100*np.array([persistent.any(axis=2).mean(),(repeat>=12).any(axis=2).mean()]),3))
    # Display code values, no linear-light, grading or exposure inference.
    for label,box in {
        "Grove":[("open soil",(640,320,1160,620))],
        "LeafFloor":[("centre",(500,240,740,480)),("upper left",(120,0,300,180))],
        "Margin":[("upper strip",(0,0,1280,160))],
        "Pool":[("glint",(240,350,460,510)),("bank",(1000,520,1280,720))],
    }.get(name,[]):
        x,y,X,Y = box
        def values(seq):
            rgb = np.mean([i[y:Y,x:X] for i in seq],axis=0)
            luma = rgb @ [.2126,.7152,.0722]
            blocks = luma.reshape((Y-y)//20,20,(X-x)//20,20).mean(axis=(1,3))
            return np.round([luma.mean(),blocks.std(),100*(luma>=240.).mean()],3)
        print(label,"mean Y, 20px block SD, Y>=240%",values(a),values(b))


def review(root):
    rows = []
    for index,(world,jobs,digest,trees,canopy) in enumerate(CASES):
        print(world,jobs)
        tags = ["Swale","Mulch"]
        before,after = [read(root,JOBS+k,tag,digest,trees,canopy) for k,tag in zip(jobs,tags)]
        assert before[0]==after[0]
        for i,name in enumerate(SITES):
            pairs = list(zip(before[2][i],after[2][i]))
            measure(name,*[[pixels(path) for path in seq] for seq in zip(*pairs)])
            print("GPU p50 ms",*[round(float(np.median(side[1][i,:,0])),3) for side in (before,after)])
            frames = [[a.as_uri(),b.as_uri(),"Hold "+str(16+2*i+j)] for j,(a,b) in enumerate(pairs)]
            rows.append(dict(label=world+" · "+name,frames=frames,walk=False,tags=tags,
                             note=NOTES[i][index]+" Two stationary captures, 14 ticks apart.",
                             source=JOBS+jobs[0]+" / "+JOBS+jobs[1]+" · 490d17ed"))
    return [rows[n] for n in (2,8,9,0,7,1,3,10,4,11,5,12,6,13)]


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root",type=Path,help="Parent of Evidence and Tests")
    args = parser.parse_args()
    stations = review(args.root.resolve())
    page = PAGE.replace("STATIONS",json.dumps(stations,ensure_ascii=True).replace("<","\\u003c"))
    path = Path(__file__).resolve().parent/"Generated/Review/Mulch.html"
    path.parent.mkdir(parents=True,exist_ok=True)
    if not path.exists():
        with path.open("x",encoding="utf-8",newline="\n") as file:
            file.write(page)
    assert path.read_text(encoding="utf-8")==page
    print(path,len(stations),"stations")

"""Check 116 solo-menu Fracture against the 114 Uplands walks and reload."""
from pathlib import Path
import re
import sys

import numpy as np

from FaciesWalk import CROPS, inputs
from FractureTrips import STUDY, screen


# Each pair uses the same screen-space rectangle. These crops exclude the
# waymark notification and foreground foliage at the respective save poses.
RUNS = {205:("Shelf",(966,126,1100,224)),207:("Sound",(358,456,442,490)),
        222:("Gorge",(1085,118,1220,221))}


def pose(log,shot):
    hits = list(re.finditer(r'\[\s*(\d+)\]LogCore: Display: Tracing Screenshot "ScreenShot'+
                            f'{shot:05d}'+r'" taken with size: 1280 x 720',log))
    if len(hits)!=1:
        raise ValueError(f"Missing or duplicate frame for shot {shot}")
    # Counters wrap after 999. Stay in the current world and use only
    # FindFloor reports preceding this capture.
    event = hits[0]
    points = re.findall(r"\[\s*"+event[1]+r"\]LogCharacterMovement: [^\n]+ FindFloor: [^\n]+"
                        r" at location X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)",log[:event.start()])
    if len(points)!=1:
        raise ValueError(f"Ambiguous player position at shot {shot}")
    return points[0]


def confirm(log,reference):
    digest,count,faces,stream,stand,old_poses = reference
    args = re.findall(r"LogInit: Command Line: (.*)",log)
    if len(args)!=1 or "-CoveMenuReview" not in args[0] or re.search(
            r"-(?:ValleyFracture|CoveSurfaceControl|CoveHumus|ValleyUplands|ValleyRavines|VerdantGenesis)\b",args[0]):
        raise ValueError("Expected menu trip without a terrain or material override")
    if "LogExit: Exiting." not in log or "VERDANT_FRACTURE fallback" in log:
        raise ValueError("Incomplete or fallback walk")
    sections = log.split("VALLEY_MESH points=")
    if len(sections)!=3:
        raise ValueError("Expected one trip and one restored valley")
    if stand[1:]!=("6.000,2.000","0.000"):
        raise ValueError("Wrong dry weather reference")
    first,restored = sections[1:]
    registrations = []
    for part in (first,restored):
        controls = (f"{count} faces={faces} fields=1 sampled={count} stream={stream} ",
                    "VERDANT_SURFACES rock=MI_Gneiss soil=MI_Fracture",
                    "VALLEY_READY recipe=8 available=1 producer=54530104 digest="+digest,
                    f"ARBOR V02 READY control=0 total={stand[0]} digest={digest} wind={stand[1]} wet={stand[2]}")
        if not part.startswith(controls[0]) or any(part.count(v)!=1 for v in controls):
            raise ValueError("Unexpected field, identity, material or weather")
        pilot = re.findall(r"VERDANT_PILOT producer=54530104 terrain="+digest+
                           r" ready=1 hold=0 contact=0 asset=0 retained=(\d+) tiles=(\d+)"
                           r" trees=(\d+) physical=(\d+) herbs=(\d+) groups=(\d+)",part)
        trees = re.findall(r"ARBOR V8 READY total=(\d+) groups=(\d+) skipped=0 digest="+digest+
                           r" producer=54530104",part)
        if len(pilot)!=1 or len(trees)!=1 or trees[0][0]!=pilot[0][2]:
            raise ValueError("Wrong producer, terrain or incomplete stand")
        registrations.append((pilot[0],trees[0]))
    if registrations[0]!=registrations[1]:
        raise ValueError("Changed stand after restore")
    if [pose(first,s) for s in (10,14,15)]!=old_poses:
        raise ValueError("Unequal player positions")
    pre,post = [np.array(pose(part,s),float) for part,s in ((first,16),(restored,18))]
    if "GENESIS_NOTICE Waymark saved" not in first or np.any(pre[:2]!=post[:2]) or abs(post[2]-pre[2])>.25:
        raise ValueError("Unmatched waymark")
    return post[2]-pre[2]


def compare(root,seed):
    label,rect = RUNS[seed]
    old_name,digest,wall = STUDY[seed]
    old = "114-"+old_name
    new = "116-"+label+"WalkA"

    def log(run):
        return (root/"Evidence"/(run+".log")).read_text(encoding="utf-8",errors="replace")
    reference = inputs(log(old),"MI_Fracture")
    if reference[0]!=digest:
        raise ValueError("Wrong control")
    dz = confirm(log(new),reference)
    print(new,digest,"restored dz cm",round(float(dz),3))

    def sample(run,shot,region):
        folder = root/"Tests"/run/"Saved/Screenshots/WindowsEditor"
        left,top,right,bottom = region
        rgb = screen(folder,shot)[top:bottom,left:right]
        y = rgb@[.2126,.7152,.0722]
        return [np.median(y),y.std(),np.mean(np.hypot(*np.gradient(y))),100*np.mean(rgb.max(2)==255)]
    pairs = [(7,10,CROPS[digest][7]),(11,14,wall),(12,15,CROPS[digest][12]),(16,18,rect)]
    if seed==222:
        # Keep the prior witness even though changed foliage crosses it.
        # Also show the clear right portion, chosen after inspecting shot 15.
        pairs.insert(3,(12,15,(1246,186,1274,271)))
    route = "BookRoute-"+new
    for a,b,area in pairs:
        pair = [sample(route if a==16 else old,a,area),sample(route,b,area)]
        print(a,b,area,"Y median, sd, gradient, clip %",np.round(pair,2).tolist())


if __name__=="__main__":
    for key in RUNS:
        compare(Path(sys.argv[1]),key)

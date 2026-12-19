"""Fixed-step native route. Preserve consecutive frames and compare identical eyes."""
from pathlib import Path
import re
import subprocess
import sys

# W is held for the approach. Keep the walker stationary after menu-route frame 1098.
RUNS=((1000,72),(1181,72),(1321,120))


def route(place):
    from Wilderness import route as tour
    commands=[s for s in tour(place).split("1120:Genesis.BookRoute Stand")[0].strip(",").split(",")
              if not s.endswith((":Shot","BookRoute Frame"))]
    commands.extend(("1120:Genesis.BookRoute Stand","1180:Genesis.BookRoute ReadEye",
                     "1260:Genesis.BookRoute Zenith","1320:Genesis.BookRoute ReadEye",
                     "1441:Genesis.BookRoute ReadEye","1444:Genesis.BookRoute Resume"))
    commands.extend(f"{n}:Shot" for first,length in RUNS for n in range(first,first+length))
    return ",".join(sorted(commands,key=lambda s:int(s.split(":")[0])))


def frames(root,name):
    log=(root/"Evidence"/(name+".log")).read_text(errors="replace")
    assert "LogExit: Exiting." in log and "WILDWOOD_LITTER bound=1" in log
    assert not re.search(r"Fatal error|Ensure condition|: Error:|REGION_REJECT",log)
    keys=[int(n) for n in re.findall(r'CsvExecCommand : Shot" \[Frame (\d+)\]',log)]
    assert keys==[n for start,length in RUNS for n in range(start,start+length)]
    eyes=re.findall(r"REGION_EYE digest=(\w+) detached=1 xyz=([-.,\d]+) direction=([-.\d]+),([-.\d]+) fov=([\d.]+)",log)
    assert len(eyes)==3 and eyes[1]==eyes[2] and eyes[1][:2]==eyes[0][:2] and float(eyes[1][2])==90
    ids=re.findall(r"WILDWOOD_(?:BELT version=2|REGROWTH|COPSE|EXTRA layer=Juvenile|DRIFTS|BRAKES) .+?ids=(\w+)",log)
    assert len(ids)==6
    motion=log.split('CsvExecCommand : Shot" [Frame 1000]')[1].split('CsvExecCommand : Input.-key W" [Frame 1098]')[0]
    steps=re.findall(r"FindFloor: BP_ThirdPersonCharacter.*?location ([^\r\n]+)",motion)
    assert len(steps)>=90
    folder=root/"Tests"/("BookRoute-"+name)/"Saved/Screenshots/WindowsEditor"
    files=sorted(folder.glob("ScreenShot*.png"))
    assert len(files)==len(keys) and all(p.stem==f"ScreenShot{i:05d}" for i,p in enumerate(files))
    return (ids,eyes,steps),"WOODLAND_CANOPY complete=1" in log,folder/"ScreenShot%05d.png"


def export(root,first,second,exe,video):
    a,old,left=frames(root,first)
    b,new,right=frames(root,second)
    assert a==b and not old and new
    assert not video.exists() and video.suffix==".mp4"
    # No frame interpolation or speed changes. Left control, right enlarged crowns.
    args=[exe,"-hide_banner","-nostats","-loglevel","error","-xerror","-filter_complex_threads","1"]
    for path in (left,right):
        args+=["-threads","1","-framerate","24","-start_number","0","-i",str(path)]
    subprocess.run(args+["-n","-filter_complex","[0:v][1:v]hstack=inputs=2",
        "-frames:v",str(sum(n for _,n in RUNS)),"-c:v","libx264","-threads","2",
        "-preset","veryfast","-crf","16","-pix_fmt","yuv420p","-movflags","+faststart",str(video)],check=True)
    decoded=subprocess.run([exe,"-hide_banner","-loglevel","error","-xerror","-threads","1",
        "-i",str(video),"-progress","pipe:1","-f","null","-"],capture_output=True,text=True,check=True)
    assert int(re.findall(r"frame=(\d+)",decoded.stdout)[-1])==sum(n for _,n in RUNS)
    print("PASS",first,second,a[1],video)


if __name__=="__main__":
    if sys.argv[1]=="--route":
        print(route(sys.argv[2]))
    else:
        export(Path(sys.argv[1]),*sys.argv[2:5],Path(sys.argv[5]))

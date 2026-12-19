"""Sweep the temporary editor camera over the elected Wildwood riffle."""
from pathlib import Path
import sys
import re

from WoodlandPublication import read

from Cove import book_route
from Package import run_installed


def glide(fixed=False):
    prefix=book_route("menu","Wildwood").split("1120:Shot,")[0].rstrip(",")
    commands=[prefix,"1120:Genesis.BookRoute Glide00"]
    for step in range(49):
        commands.append(f"{1190+step}:Genesis.BookRoute Glide{step:02}")
        if not step%4:
            commands.append(f"{1190+step}:Shot")
    if fixed:
        commands.append("1250:Genesis.BookRoute Glide24")
        for n in range(1300,1313):
            commands.extend((f"{n}:Genesis.BookRoute RidgeEye",f"{n}:Shot"))
        return ",".join(commands+["1340:Genesis.BookRoute Resume","1390:Genesis.BookRoute ReadEye","1391:Shot"])
    return ",".join(commands+["1270:Genesis.BookRoute Resume","1320:Genesis.BookRoute ReadEye","1321:Shot"])


def check(log,control,spindrift=False,crests=False,fixed=False):
    text=log.read_text(errors="replace")
    assert "LogExit: Exiting." in text and "-WoodlandRunCheck" in text
    assert not re.search(r"REGION_REJECT|: Error:|Fatal error|Ensure condition|Failed to compile Material",text)
    assert "-WildwoodWater" not in text and "-WildwoodStudy" not in text
    assert ("-SpindriftWater" in text)==spindrift
    assert ("-CrestWater" in text)==crests and sum((control,spindrift,crests))<=1
    assert ("-RiffleHold" in text)==fixed
    if control:
        assert not spindrift and "-WoodlandOutlet" in text and "WILDWOOD_RIVER film=M_RiverOutlet sampled=0 points=61809 bytes=0" in text
    else:
        assert "-WoodlandOutlet" not in text
        if spindrift or crests:
            film="M_RiffleCrests" if crests else "M_RiffleSpray"
            assert re.findall(r"WILDWOOD_RIVER ([^\r\n]+)",text)==[
                f"film={film} sampled=61809 points=61809 bytes=988944"]
        else:
            assert run_installed(text,False)
        assert re.search(r"WILDWOOD_OPTICS vertices=61809 missing=0 .* error_m=0\.0000000\d\d",text)
    poses=re.findall(r"REGION_SITE name=Glide(\d+) digest=845b1ddb xyz=([-\d.,]+) target=([-\d.,]+)",text)
    assert [int(p[0]) for p in poses]==[0]+list(range(49))+([24] if fixed else [])
    if fixed:
        assert poses[-1]==poses[25]
        assert "-Deterministic -fps=24" in text
        cmds=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',text)
        assert ",".join(n+":"+cmd for cmd,n in cmds)==glide(True)
        eyes=re.findall(r"RIDGE_EYE detached=1 xyz=([-\d.,]+) direction=([-\d.,]+) fov=83\.000 (sun=[^\r\n]+)",text)
        assert len(eyes)==13 and len(set(e[:2] for e in eyes))==1
        assert eyes[0][0]==poses[-1][1]
    assert len({p[2] for p in poses})==1
    assert len({p[1] for p in poses})==49
    assert "REGION_EYE digest=845b1ddb detached=0" in text
    water=re.findall(r"REGION_WATER site=Glide\d+ (reach=[^\r\n]+)",text)
    assert len(water)==len(poses) and len(set(water))==1
    frames=sorted((log.parents[1]/"Tests"/("BookRoute-"+log.stem)/"Saved/Screenshots/WindowsEditor").glob("ScreenShot*.png"))
    assert len(frames)==(42 if fixed else 29),len(frames)
    return (poses,water,eyes) if fixed else (poses,water)


def highlights(log):
    """Bright connected marks, including reflection and gravel. Not a foam mask."""
    import numpy as np
    from PIL import Image
    folder=log.parents[1]/"Tests"/("BookRoute-"+log.stem)/"Saved/Screenshots/WindowsEditor"
    counts=[]
    for frame in range(15,28):
        with Image.open(folder/f"ScreenShot{frame:05}.png") as pic:
            assert pic.size==(1280,720)
            rgb=np.asarray(pic.convert("RGB"),dtype=np.float32)
        # Follow the near run as the camera crosses from left bank to right.
        # Report the last three glare-dominated frames separately.
        mid=round(866-45*(frame-15))
        roi=rgb[424:696,mid-157:mid+157,:]
        y=roi@np.array([.2126,.7152,.0722])
        integral=np.pad(y,13,mode="reflect").cumsum(0).cumsum(1)
        mean=(integral[26:,26:]-integral[:-26,26:]-integral[26:,:-26]+integral[:-26,:-26])/676.
        marks=(y>172)&(y-mean>=24)&(roi[:,:,2]>137)
        peak=large=0
        for row,col in zip(*marks.nonzero()):
            if not marks[row,col]:
                continue
            queue=[(row,col)]
            marks[row,col]=False
            for i,j in queue:
                for a in range(max(0,i-1),min(i+2,len(y))):
                    for b in range(max(0,j-1),min(j+2,len(y[0]))):
                        if marks[a,b]:
                            queue.append((a,b))
                            marks[a,b]=False
            peak=max(peak,len(queue))
            if len(queue)>=96:
                large+=len(queue)
        counts.append((peak,large,float(y.mean()),float(np.mean(y>245))*100))
    print(log.stem,"largest bright mark per frame",[k for k,*_ in counts])
    print("15–24 median largest / large area / luma, 25–27 mean glare %",
          *np.median(counts[:10],axis=0)[:3].round(2),np.mean(counts[10:],axis=0)[3].round(3))
    return counts


def moving_detail(luma):
    """Track local changes downstream in screen space. No velocity inference."""
    import numpy as np
    # The camera at Glide24 faces downstream. Below the centre, the flow
    # recedes toward the top of the screen. Remove static bed and light.
    assert luma.shape==(13,272,224)
    moving=luma-np.median(luma,axis=0)
    now=moving[:-1,52:-52,12:-12]
    norm=float(np.linalg.norm(now))
    def score(shift):
        later=moving[1:,52-shift:220-shift,12:-12]
        return float(np.sum(now*later))/max(norm*float(np.linalg.norm(later)),1.e-6)
    def best(direction):
        return max((round(score(direction*d),4),direction*d) for d in range(3,49))
    return round(float(np.std(now)),3),round(score(0),4),best(1),best(-1)


def track(log):
    import numpy as np
    from PIL import Image
    folder=log.parents[1]/"Tests"/("BookRoute-"+log.stem)/"Saved/Screenshots/WindowsEditor"
    crops=[]
    for i in range(28,41):
        with Image.open(folder/f"ScreenShot{i:05d}.png") as pic:
            assert pic.size==(1280,720)
            crops.append(np.asarray(pic.convert("RGB").crop((528,424,752,696)),dtype=float)@[.2126,.7152,.0722])
    assert all(np.any(a!=b) for a,b in zip(crops,crops[1:])), "duplicated still"
    print("Fixed camera luma deviation, static r, best downstream/upstream (r, pixels):",
          moving_detail(np.stack(crops)))


def visits(log):
    windows=log.stem.endswith("Smoke")
    read(log,windows)
    corrie="Corrie" in log.stem
    data=log.read_text(errors="replace")
    for visit in data.split("VALLEY_GENESIS recipe=8")[1:]:
        assert run_installed(visit,corrie)
        assert not run_installed(visit,not corrie)
        assert not run_installed(visit+visit,corrie)
        # Older captures have no independent allocator observation.
        note="WILDWOOD_OPTICAL_BUFFER allocated_bytes="
        if note in visit:
            capacity,=re.findall(note+r"(\d+)\b",visit)
            payload=(65425 if corrie else 61809)*16
            assert int(capacity)>=payload
            assert run_installed(visit.replace(note+capacity,note+str(payload+8192)),corrie)
        for before,after in (("film=M_WhiteRun","film=M_RiverOutlet"),(" sampled="," sampled=0"),
                             (" bytes="," bytes=1"),(" points="," points=-")):
            assert not run_installed(visit.replace(before,after),corrie)
        if not windows:
            line,=re.findall(r"WILDWOOD_OPTICS vertices=(\d+) missing=0 inland=\d+ peak_m=[.\d]+ error_m=([.\d]+)",visit)
            assert int(line[0])==(65425 if corrie else 61809) and float(line[1])<1.e-6
    print("PASS installed film and canopy",log.stem)


if __name__=="__main__":
    if sys.argv[1]=="--glide":
        print(glide())
    elif sys.argv[1]=="--fixed":
        print(glide(True))
    elif sys.argv[1]=="--crests":
        a,b=map(Path,sys.argv[2:])
        assert check(a,False,fixed=True)==check(b,False,crests=True,fixed=True)
        print("PASS matched riffle, fixed eye, weather, return")
        for log in (a,b):
            highlights(log)
            track(log)
    elif sys.argv[1]=="--spindrift":
        assert check(Path(sys.argv[2]),False)==check(Path(sys.argv[3]),False,True)
        print("PASS WhiteRun and riffle spray on the same reach, scan and return")
        for name in sys.argv[2:]:
            highlights(Path(name))
    elif sys.argv[1]=="--visits":
        assert len(sys.argv)>2
        for name in sys.argv[2:]:
            visits(Path(name))
    else:
        assert check(Path(sys.argv[1]),True)==check(Path(sys.argv[2]),False)
        print("PASS fixed reach, 49 matching positions and return to pawn")

"""Verify the integration rehearsal and film against the WindwardWalk input route."""
import argparse
import hashlib
from pathlib import Path
import re
import struct


def trace(path, film):
    return inspect(path.read_text(encoding="utf-8",errors="replace"),film)


def inspect(text,film):
    count=236 if film else 0
    if (text.count("Log file closed,")!=1 or
            re.findall(r"GAZE_HUMAN PASS frame=767 shots=(\d+)",text)!=[str(count)] or
            re.search(r"GAZE_HUMAN (FAIL|DEFER)|: Error:|Ensure condition failed|Fatal error",text) or
            set(re.findall(r"GENESIS_ISLAND digest=(\w+)",text))!={"84a44bd3"}):
        raise ValueError("Incomplete or different world")
    pattern=(r"GAZE_WALK sample=(\d+) phase=(\d+) first=(\d+) gap=([\d.]+) "
             r"fov=([\d.]+) orbit=([\d.]+) heading=([\d.]+) prints=(\d+)")
    rows=[tuple(map(float,row)) for row in re.findall(pattern,text)]
    if [r[0] for r in rows]!=[0,60,119,172,265,316,379,452,492,548,608,678,758]:
        raise ValueError("Missing or duplicate route markers")
    for sample,phase,eye,gap,fov,look,turn,photos in rows:
        finder=sample in (452,492,548)
        if (phase!=(4 if finder else 2 if sample in (379,608) else 0)
                or eye!=(sample in (172,265)) or photos!=(sample>=548)
                or abs(fov-(39.598 if finder else 90.))>.01 or turn>.05
                or not (50<gap<100 if eye or finder else 300<gap<400)
                or not (look>65 if sample==60 else look<1)):
            raise ValueError(f"Camera, heading or photograph mismatch at {sample}")
    events=re.findall(r'GAZE_WALK sample=(?:492|548) |Tracing Screenshot "ScreenShot\d+"|FIELD_PRINT \S+',text)
    ids=re.findall(r'Tracing Screenshot "ScreenShot(\d+)" taken with size: (\d+) x (\d+)',text)
    if film:
        finder=re.findall(r"GAZE_FINDER sample=(\d+) phase=(\d+)",text)
        if ([int(row[0]) for row in finder]!=list(range(385,453)) or
                finder[0][1]!="2" or finder[-1][1]!="4" or "FIELD_RELEASE reason=" in text or
                "-GazeFilm20" not in text or "-FieldLatency" not in text):
            raise ValueError("Incomplete raise or unplanned release")
    shutter=164 if film else 0
    if (len(ids)!=count+1 or len(events)!=len(ids)+3 or
            events[shutter:shutter+4]!=["GAZE_WALK sample=492 ",
            'Tracing Screenshot "ScreenShot'+ids[shutter][0]+'"',
            "FIELD_PRINT ok=1","GAZE_WALK sample=548 "]):
        raise ValueError("Expected one verified shutter in the gap")
    return rows,ids


def verify(dry,film,directory):
    baseline,_=trace(dry,False)
    rows,ids=trace(film,True)
    if any(abs(x-y)>.001 for a,b in zip(baseline,rows) for x,y in zip(a,b)):
        raise ValueError("Camera differs from the rehearsal")
    first=int(ids[0][0])
    if [int(i) for i,_,_ in ids]!=list(range(first,first+237)):
        raise ValueError("Interleaved or missing captures")
    paths=[]
    for i,w,h in ids:
        path=directory/f"ScreenShot{i}.png"
        with path.open("rb") as f:
            head=f.read(24)
        if (head[:8]!=b"\x89PNG\r\n\x1a\n" or
                struct.unpack(">II",head[16:])!=(int(w),int(h))):
            raise ValueError(f"Incorrect PNG dimensions for {path.name}")
        paths.append(path)
    if len({row[1:] for row in ids})!=1:
        raise ValueError("Viewport changed")
    for p in (dry,film,paths[164]):
        print(p.name,hashlib.sha256(p.read_bytes()).hexdigest())
    print("First leg",paths[0].name,paths[163].name,"second leg",paths[165].name,paths[-1].name)
    print("PASS matching 13 samples and 236 frames plus the separate shutter")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for key in ("rehearsal","film","screenshots"):
        parser.add_argument(key,type=Path)
    args=parser.parse_args()
    verify(args.rehearsal,args.film,args.screenshots)

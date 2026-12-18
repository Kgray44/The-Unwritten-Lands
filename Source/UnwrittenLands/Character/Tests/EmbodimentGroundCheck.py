"""Compare matched UE movement runs. Windows are selected from control only."""
from pathlib import Path
import argparse
import re
import numpy as np


def require(condition, message):
    if not condition:
        raise ValueError(message)


def read(path):
    text = path.read_text(encoding="utf-8-sig", errors="replace")
    require("Log file closed" in text and "EMBODY_GROUND PASS" in text and not re.search(
        r"LogPython: Error:|Fatal error|Ensure condition failed|EMBODY_GROUND (FAIL|DEFER)", text),
        f"Incomplete or failed run {path}")
    (rate, course), = re.findall(r"EMBODY_GROUND start hz=(\d+) course=(\d)", text)
    hz = int(rate)
    trial = course == "1"
    command, = re.findall(r"LogInit: Command Line: (.+)", text)
    flags = {s.lower() for s in command.split() if s.startswith("-") and not
             s.lower().startswith(("-abslog=", "-execcmds=", "-modelcontextprotocolport="))}
    rows = np.array([[float(v) for v in line.split()] for line in re.findall(
        r"EMBODY_STEP ([^\r\n]+)", text)])
    n = round(hz*(11.5 if trial else 8.25))
    require(rows.shape==(n,38) and np.isfinite(rows).all(), "Incomplete pose set")
    require(np.all(rows[:,0]==np.arange(n)) and np.max(abs(np.diff(rows[:,1])-1/hz))<.0002,
            "Animation samples are not consecutive")
    require(np.all(np.isin(rows[:,2],[0,1])) and np.all(np.diff(rows[:,3:5],axis=0)>=0),
            "Bad ground or cumulative counters")
    return hz, trial, flags, rows


def lengths(bones):
    return np.linalg.norm(bones[:,[1,2,3,5,6,7]]-bones[:,[2,3,4,6,7,8]],axis=2)


def compare(base, test):
    hz, trial, control_flags, a = read(base)
    rate, course, candidate_flags, b = read(test)
    require(hz==rate and trial==course and a.shape==b.shape, "Different routes")
    if trial:
        require(candidate_flags==control_flags|{"-explorerfooting"} and
                "-explorerfooting" not in control_flags, "Use matched course flags")
    else:
        require(control_flags==candidate_flags|{"-explorerstockfeet"} and
                "-explorerstockfeet" not in candidate_flags, "Use matched regular flags")
    require(a[-1,3]==0 and b[-1,3]>0, "Missing control or no live contact probes")
    probes = np.diff(b[:,3])
    require(np.all(probes<=4) and np.all(probes[b[1:,2]==0]==0), "Unexpected trace burst or airborne probe")
    root_error = np.max(np.linalg.norm(a[:,5:8]-b[:,5:8],axis=1))
    require(root_error<=.1 and np.array_equal(a[:,2],b[:,2]), f"Capsule or flight difference {root_error}")
    before, after = (r[:,11:].reshape(-1,9,3) for r in (a,b))
    segment = np.max(abs(lengths(after)-lengths(before)))
    require(segment<.1, f"Leg segment changed {segment}")
    delta = np.linalg.norm(after-before,axis=2)
    require(np.max(delta[:,0])<2.85, "Pelvis exceeded compensation limit")
    print(f"{hz} Hz. Max capsule change {root_error:.4f} cm, leg length change {segment:.4f} cm")
    print(f"Peak pelvis change {delta[:,0].max():.3f} cm, peak joint change {delta.max():.3f} cm.")
    print(f"Probes {int(b[-1,3])} in {len(a)} samples. Footstep events {int(a[-1,4])} to {int(b[-1,4])}.")
    print("Correction step p95 and max in cm",np.percentile(
        np.linalg.norm(np.diff(after-before,axis=0),axis=2),[95,100]))
    if not trial:
        # Report same low-ball samples on each arm. Use the control
        # capsule centre as the reference because the island is uneven.
        ball = before[:,[4,8],2]-a[:,7,None]+92.15
        moving = np.linalg.norm(a[:,8:10],axis=1)>180.
        low = (ball<6.) & (a[:,2,None]==1) & moving[:,None]
        stamp = a[:,0]/hz
        travel = [np.linalg.norm(np.diff(p[:,[4,8],:2],axis=0),axis=2) for p in (before,after)]
        for title,start,end in (("Walk",.5,2.5),("Sprint",2.5,4.2),("Reverse",5.95,6.7),("Right",6.7,7.45)):
            phase = (stamp>=start)&(stamp<end)&moving&(a[:,2]==1)
            require(phase.sum()>=4 and np.max(delta[phase][:,[4,8]])>.1,"No moving correction on "+title)
            mask = phase[1:,None]&phase[:-1,None]&low[1:]&low[:-1]
            if mask.any():
                x,y = (s[mask] for s in travel)
                print(f"{title} n={len(x)} low ball median cm/frame {np.median(x):.2f} -> {np.median(y):.2f}")
            else:
                print(title,"no paired low samples")
        print("PASS ordinary outfit, movement, landing and leg lengths. Inspect the film separately.")
        return

    # Measure near-ground travel on the flat lane. Use identical sides and
    # timestamps for both arms, including cases where the correction lifts a foot.
    speed = np.linalg.norm(a[:,8:10],axis=1)
    flat = (a[:,2]==1) & (a[:,5]<2540)
    ball = before[:,[4,8],2]-16000
    steps = [np.linalg.norm(np.diff(p[:,[4,8],:2],axis=0),axis=2)*hz for p in (before,after)]
    for title,lo,hi in (("Slow",145,225),("Walk",428,432),("Sprint",758,762)):
        gait = (speed>lo) & (speed<hi) & flat
        low = gait[:,None] & (ball<5.)
        mask = low[1:] & low[:-1]
        require(mask.sum()>=4, f"Insufficient low ball samples for {title}")
        x,y = (s[mask] for s in steps)
        print(f"{title} n={len(x)} speed in cm/s, median {np.median(x):.2f} -> {np.median(y):.2f}, "
              f"mean {x.mean():.2f} -> {y.mean():.2f}, p90 {np.percentile(x,90):.2f} -> {np.percentile(y,90):.2f}")
        if title=="Sprint":
            require(np.median(y)<np.median(x) and y.mean()<x.mean(), "Inspect sprint support")
    require(b[-1,4]>0,"No plant events")
    print("PASS matched course and reduced sprint slip in the control-defined low ball window")


if __name__=="__main__":
    cli = argparse.ArgumentParser()
    cli.add_argument("control",type=Path)
    cli.add_argument("candidate",type=Path)
    options = cli.parse_args()
    compare(options.control,options.candidate)

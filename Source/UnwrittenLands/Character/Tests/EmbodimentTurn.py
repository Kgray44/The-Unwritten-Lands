"""Check two fixed-clock Look takes. The finish, cut, weather, camera and
aim must match. Only the fraction of turn inertia may change. Group offsets
are shader inputs in world cm, before vertex weights or collision limits.
"""
import argparse
from pathlib import Path
import re

import numpy as np
from PIL import Image

from EmbodimentGlare import reel


def read(path, active):
    material, frames, _ = reel(path)
    text = path.read_text(encoding="utf-8-sig", errors="replace")
    args = re.search(r"LogInit: Command Line: (.+)", text)[1].lower().split()
    if (material not in ("M_SmileFace Wren","M_ChestnutFace Wren","M_LarkFace Lark","M_LarkFace Finch") or "-turnreel" not in args or
            ("-explorerswing" in args)!=active or "-smilereel" in args):
        raise ValueError("Use the Wren cut with Smile or Chestnut and -TurnReel, baseline first")
    switches = {k for k in args if k.startswith("-") and
                not k.startswith(("-abslog=", "-execcmds=", "-modelcontextprotocolport="))}
    found = re.findall(r"EMBODY_TURN i=(\d+) gain=(\S+) world_yaw=(\S+) pitch=(\S+) wet=(\S+) tips=(\S+)",text)
    if len(found)!=312 or any(int(item[0])!=i for i,item in enumerate(found)):
        raise ValueError("Missing turn records")
    info = np.array([list(map(float, row[1:5])) for row in found])
    tips = np.array([list(map(float, row[5].split(","))) for row in found]).reshape(312,3,3)
    if (not np.isfinite(info).all() or not np.isfinite(tips).all() or
            not np.all(info[:,0]==(.86 if active else 0.)) or
            np.linalg.norm(tips,axis=2).max()>2.501):
        raise ValueError("Invalid turn strength or movement")
    if (np.min(info[:,3])<0 or np.max(info[:,3])>1 or
            np.max(info[12:35,3])>.05 or np.min(info[125:148,3])<.25):
        raise ValueError("Need one dry and one wet turn")
    info[:,1] = np.rad2deg(np.unwrap(np.deg2rad(info[:,1])))
    if abs(np.median(info[42:76,1])-np.median(info[149:184,1]))<50.:
        raise ValueError("Both head turns must play")
    return switches-{"-explorerswing"},frames,info[:,1:],tips


def compare(a,b):
    flags,before,basepose,still = read(a, False)
    candidate,after,pose,moving = read(b, True)
    if (flags!=candidate or set(before)&set(after) or
            not np.allclose(basepose,pose,rtol=0.,atol=[.02,.02,.001])):
        raise ValueError("Take options, framing, pose or moisture changed")
    change = moving-still
    distance = np.linalg.norm(change,axis=2)
    quiet = np.r_[65:81,180:194,290:312]
    print("Largest held change in cm",np.round(distance[quiet].max(axis=0),4))
    if np.max(distance[quiet])>.16:
        raise ValueError("Turn did not settle during the hold")
    for label,start,end in (("dry",12,35),("rain",125,148)):
        gap = distance[start:end]
        peaks = gap.max(axis=0)
        if peaks.min()<.02:
            raise ValueError("No measured response at one of the three anchors")
        most = start+int(np.argmax(gap.max(axis=1)))
        # The two temple anchors straddle the pivot. Project the difference
        # between them on the current facing axis to reject common drift.
        yaw = np.deg2rad(pose[start:end,0])
        forward = np.stack((np.cos(yaw),np.sin(yaw)),axis=1)
        signed = (forward*(change[start:end,0,:2]-change[start:end,1,:2])).sum(axis=1)
        direction = pose[end-1,0]-pose[start,0]
        aligned = signed*np.sign(direction)
        if (abs(direction)<20. or aligned.min()>-.02 or aligned.max()<.02 or
                np.argmin(aligned)>=np.argmax(aligned)):
            raise ValueError("Missing initial lag followed by recovery across the temples")
        print(label,"range cm",np.round([signed.min(),signed.max()],4),
              "peak left/right/nape cm",np.round(peaks,4),
              "frame",most,before[most].name,after[most].name)
        # This is an image difference, not a physical measurement of hair.
        # Report it over the head area and a same-size span of background.
        values = []
        for i in range(start,end):
            with Image.open(before[i]) as u, Image.open(after[i]) as v:
                delta = np.abs(np.array(u,dtype=np.int16)[:,:,:3]-np.array(v,dtype=np.int16)[:,:,:3])
                values.append([delta[70:440,307:707].mean(),delta[70:440,:200].mean(),
                               delta[70:440,814:].mean()])
        print(label,"mean absolute RGB difference head, left and right background",
              np.round(np.mean(values,axis=0),4))
    print("EMBODY_TURN PASS two matched 312-frame takes")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("control",type=Path)
    parser.add_argument("swing",type=Path)
    args = parser.parse_args()
    compare(args.control,args.swing)

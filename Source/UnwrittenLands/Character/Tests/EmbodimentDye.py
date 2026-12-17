"""Read color samples from the actual Wren wardrobe run in a 1014x550 viewport.

Use the full 24 Hz -CheckExplorerMantle route, control first. These are
displayed RGB8 values on this camera path. They are not lighting-independent
pigments, nor a strand count or a measure of physical gloss.
"""
import argparse
import re
from pathlib import Path

import numpy as np
from PIL import Image

from EmbodimentFinish import fitted_head, selected_override


def read(log, trial):
    lines = log.read_text(encoding="utf-8-sig",errors="replace")
    if ("EMBODY_OUTFIT PASS frames=50" not in lines or "Log file closed" not in lines
            or any(t in lines for t in (": Error:", " FAIL", "GENESIS_REVIEW YIELD", "LogMaterial: Warning:"))):
        raise ValueError("Invalid wardrobe run")
    cmd, = re.findall(r"LogInit: Command Line: (.+)", lines)
    flags = {f.lower() for f in cmd.split() if f.startswith("-") and not f.lower().startswith(
        ("-abslog=","-execcmds=","-modelcontextprotocolport="))}
    label = "Chestnut" if trial else "Smile"
    if (not {"-explorerswing","-checkexplorermantle","-benchmark","-fps=24"} <= flags
            or selected_override(flags)!="M_"+label+"Face" or fitted_head(flags)!="SM_WrenFace"
            or "EMBODY_"+label.upper()+" PASS finish" not in lines):
        raise ValueError("Check hair, response and surface")
    if re.findall(r"GENESIS_FACE selected=(\d+)",lines)!=list("101234"):
        raise ValueError("Wrong weather route")
    shots = re.findall(r'Tracing Screenshot "ScreenShot(\d+)" taken with size: 1014 x 550',lines)
    if len(shots)!=50 or any(int(s)!=int(shots[0])+i for i,s in enumerate(shots)):
        raise ValueError("Need 50 consecutive 1014x550 frames")
    frames = {}
    for i in (3,4):
        path = Path("Saved/Screenshots/WindowsEditor")/("ScreenShot"+shots[i]+".png")
        with Image.open(path) as img:
            if img.size!=(1014,550):
                raise ValueError("Unexpected screenshot size")
            frames[i] = np.array(img,dtype=float)[:,:,:3]
    print(label, shots[3], shots[4])
    return flags-{"-explorerchestnut"},set(shots),frames


def samples(frames):
    for region,i,x,y,end,bottom in (
            ("side",4,480,166,526,254),("fringe",4,420,159,474,174),
            ("shade",3,448,106,523,134),("brow and eyes",3,442,183,549,215),
            ("cheek and nose",3,463,209,522,252)):
        patch = frames[i][y:bottom,x:end]
        med = np.median(patch, axis=(0,1))
        diff = np.median(abs(np.diff(patch,axis=1)))
        red = 100.*(patch[:,:,0]>240).mean()
        print(f"{region} RGB {med} red>240 {red:.2f}% across-column median delta {diff:.1f}")


def compare(before,after):
    a,ids,x = read(before,False)
    samples(x)
    if not after:
        return
    b,other,y = read(after,True)
    if a!=b or ids & other:
        raise ValueError("Require distinct runs with matching settings")
    samples(y)
    face = abs(x[3]-y[3])[183:255,442:549]
    if face.mean()>2. or np.percentile(face,95)>6.:
        raise ValueError("Check framing or face color before comparing locks")
    print(f"Face mean absolute difference {face.mean():.3f}, p95 {np.percentile(face,95):.1f}")
    print("PASS matched settings and stable central face")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before",type=Path)
    parser.add_argument("after",type=Path,nargs="?")
    args = parser.parse_args()
    compare(args.before,args.after)

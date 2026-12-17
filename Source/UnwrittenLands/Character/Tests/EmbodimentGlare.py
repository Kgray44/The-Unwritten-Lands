"""Compare raw 24 Hz portrait frames on the same inspection-camera route.

Run from the worktree with two EmbodimentReel logs. Requires Pillow and numpy.
The regions follow the Willow report. They include varying lighting, motion
and the occasional foreground raindrop. These are whole image samples.
"""
from pathlib import Path
import argparse
import re

import numpy as np
from PIL import Image

from EmbodimentFinish import ADAPTIVE, fitted_head, selected_override

IMAGES = Path("Saved/Screenshots/WindowsEditor")
REGIONS = (
    ("temple",range(251,264),518,140,38,87),
    ("crown",range(226,235),491,65,73,58),
)


def reel(path):
    text = path.read_text(encoding="utf-8-sig",errors="replace")
    line, = re.findall(r"LogInit: Command Line: (.+)",text)
    args = line.split()
    face = selected_override(args)
    if not face or not {"-ExplorerShots","-benchmark","-fps=24","-ExplorerOutfit"}<=set(args):
        raise ValueError("Require a 24 Hz fitting")
    if (any(s in text for s in (": Error:","EMBODY_FILM FAIL","LogMaterial: Warning:","GENESIS_REVIEW YIELD"))
            or "Log file closed" not in text or "EMBODY_FILM PASS frames=312 elapsed=13.000" not in text):
        raise ValueError("Incomplete or failed reel")
    climate = re.findall(r"GENESIS_FACE selected=(\d+)",text)
    if climate!=["1","3","1"]:
        raise ValueError("Unexpected weather sequence")
    frames = re.findall(r'Tracing Screenshot "(ScreenShot(\d+))" taken with size: (\d+) x (\d+)',text)
    if len(frames)!=312:
        raise ValueError("Require all 312 screenshots")
    files = []
    for i,(stem,serial,w,h) in enumerate(frames):
        file = IMAGES/(stem+".png")
        if (int(serial)!=int(frames[0][1])+i or (w,h)!=("1014","550") or not file.is_file()):
            raise ValueError("Frame sequence or framing mismatch")
        files.append(file)
    samples = re.findall(r"EMBODY_REEL frame=(\d+) wet=([\d.]+) drift=([\d.]+) fov=([\d.]+)",text)
    if len(samples)!=13 or any(int(s[0])!=24*i or float(s[3])!=45 for i,s in enumerate(samples)):
        raise ValueError("Mismatched lens readings")
    control = "-lindensheencontrol" in {k.lower() for k in args}
    if face in ("M_LindenFace", *ADAPTIVE):
        surface = re.findall(r"EMBODY_FINISH frame=(\d+) inset=([\d.]+) diffusion=([\d.]+)",text)
        if surface!=[(str(24*i),"0.520","0.000" if control else "1.000") for i in range(13)]:
            raise ValueError("Linden material readings missing or mismatched")
        if control:
            face += " sheen control"
    elif control:
        raise ValueError("Linden required for sheen control")
    if face in ("M_ChestnutFace","M_LarkFace") and re.findall(r"EMBODY_COMB contrast=([\d.]+)",text)!=["0.860"]:
        raise ValueError("Chestnut sensitivity mismatch")
    if face in ("M_SableFace","M_SmileFace","M_ChestnutFace","M_LarkFace"):
        flat = "-SableControl" in args
        if re.findall(r"EMBODY_FIBER depth=([\d.]+)",text) != ["0.000" if flat else "1.200"]:
            raise ValueError("Missing or mismatched FiberDepth")
        if flat:
            face+=" control"
    model = fitted_head(args)
    if model in ("SM_RowanFace","SM_AshFace","SM_ElmFace","SM_WrenFace","SM_LarkFace","SM_FinchFace"):
        if control:
            raise ValueError("Keep sheen comparisons on Briar")
        face += " "+model[3:-4]
    return face,files,samples


def values(files,indices,x,y,w,h):
    coverage,brightness = [],[]
    for i in indices:
        with Image.open(files[i]) as img:
            if img.size!=(1014,550):
                raise ValueError("Frame dimensions changed")
            rgb = np.asarray(img)[y:y+h,x:x+w,:3]
            coverage.append((rgb>=[250,240,210]).all(axis=2).mean()*100.)
            brightness.append(np.percentile(rgb.astype(float)@[.2126,.7152,.0722],95))
    return [round(float(v),3) for v in (np.median(coverage),max(coverage),
            np.median(brightness),np.median(np.abs(np.diff(coverage))))]


def banding(files,indices,box):
    """Contrast of dark-to-gold stripes on the side facing the sun.

    Whole-frame motion and ambient light also affect this image sample.
    Report mean luma to flag a change caused by darkening everything.
    """
    x0,y0,x1,y1 = box
    contrast,brightness = [],[]
    for i in indices:
        with Image.open(files[i]) as img:
            if img.size!=(1014,550):
                raise ValueError("Frame dimensions changed")
            rgb = np.asarray(img)[y0:y1,x0:x1,:3]
            y = rgb.astype(float)@[.2126,.7152,.0722]
            contrast.append(np.percentile(np.abs(y[:,4:]-y[:,:-4]),90))
            brightness.append(y.mean())
    return [round(float(v),3) for v in (np.median(contrast),max(contrast),np.median(brightness))]


def compare(a,b):
    runs = [reel(p) for p in (a,b)]
    if runs[0][0]==runs[1][0] or set(runs[0][1]) & set(runs[1][1]) or runs[0][2]!=runs[1][2]:
        raise ValueError("Need separate takes with distinct finishes and matched lens, drift and wetness")
    if "M_LindenFace sheen control" in (runs[0][0],runs[1][0]):
        if (runs[0][0],runs[1][0])!=("M_LindenFace sheen control","M_LindenFace"):
            raise ValueError("Use Linden control then Linden with the same inset")
        print("Matched inset with LockDiffusion 0 then 1")
    else:
        print("Whole portrait comparison, including any difference in lock position")
    for name,files,_ in runs:
        print(name,files[0].name,files[-1].name)
        for region,indices,box in (("rain",range(151,160),(624,161,646,242)),
                                   ("sun",range(251,264),(518,140,556,227))):
            print(region,"temple p90 contrast median/peak, mean luma median",banding(files,indices,box))
        for region,*spec in REGIONS:
            print(region,"warm median/peak %, median p95 luma, median step pp",values(files,*spec))


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before",type=Path)
    parser.add_argument("after",type=Path)
    opts = parser.parse_args()
    compare(opts.before,opts.after)

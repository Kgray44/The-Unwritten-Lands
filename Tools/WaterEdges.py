"""Compare fixed Windward rock and boot views. Image diagnostics, not a release gate."""
from pathlib import Path
import argparse
import numpy as np
from PIL import Image
from FoamPixels import images

# Water immediately beside the boulder and between both boots at 2048x1280.
WINDOWS={"rock":(1140,585,1260,760),"side":(982,695,1130,865)}


def capture(log,folder,lace=False):
    text=log.read_text(errors="replace")
    if "GENESIS_CONTACT_SURVEY PASS" not in text or "GENESIS_RILL recipe (1166, 512.0, 84.0, 7)" not in text:
        raise ValueError("Expected completed Windward 7 contact survey")
    shots={}
    for action,view,name in images(text):
        if action not in WINDOWS:
            continue
        with Image.open(folder/(name+".png")) as im:
            if im.size!=(2048,1280) or (view["width"],view["height"])!=im.size:
                raise ValueError("Require native 2048x1280")
            # Include the right lace and its adjacent water for channel tests.
            area=(1080,705,1240,925) if lace and action=="side" else WINDOWS[action]
            window=im.crop(area).convert("RGB")
            rgb=np.asarray(window,dtype=np.float32)
            luma=rgb @ np.array([.2126,.7152,.0722],dtype=np.float32)
        key=(action,view["t"])
        if key in shots:
            raise ValueError("Repeated pose")
        shots[key]=view,rgb if lace else luma
    if any(sum(k[0]==action for k in shots)!=3 for action in WINDOWS):
        raise ValueError("Expected three frames each at boot and rock")
    return shots


def lace_change(shots,control):
    """Fixed control mask, display RGB units. This does not isolate water depth."""
    if shots.keys()!=control.keys() or any(shots[k][0]!=control[k][0] for k in control):
        raise ValueError("Different frame times or projection")
    keys=sorted(k for k in control if k[0]=="side")
    a=np.stack([control[k][1] for k in keys])
    b=np.stack([shots[k][1] for k in keys])
    def pale(rgb):
        r,g,blue=rgb.transpose(3,0,1,2)
        return (g>=175.) & (g-r>=6.) & (g-blue>=3.)
    mask=pale(a)
    if not mask.any():
        raise ValueError("No pale green control region")
    return dict(control_pixels=int(mask.sum()), retained=int((mask&pale(b)).sum()),
                shift_rgb=[round(float(v),2) for v in (b-a)[mask].mean(axis=0)],
                absolute_mae=float(np.abs(b-a)[mask].mean()))


def describe(shots,control):
    if shots.keys()!=control.keys():
        raise ValueError("Different frame times")
    for action in WINDOWS:
        frames=[]
        baseline=[]
        for key in sorted(shots):
            if key[0]!=action:
                continue
            pose,luma=shots[key]
            if pose!=control[key][0]:
                raise ValueError(f"Changed lens or transform at {key}")
            frames.append(luma)
            baseline.append(control[key][1])
        values=np.stack(frames)
        reference=np.stack(baseline)
        # Keep a fixed pixel mask across controls. If a bright patch remains
        # with WakeGain zero, a change in foam alone cannot explain it.
        bright=reference>=210.
        count=int(bright.sum())
        retained=int((bright & (values>=210.)).sum())
        bright_shift=(values-reference)[bright].mean() if count else None
        shift=f"{bright_shift:+.2f}" if count else "n/a"
        # Report both hard neighbouring transitions and remaining contrast.
        # Removing lighting altogether can also lower the transition count.
        gradients=np.concatenate([np.abs(np.diff(values,axis=i)).ravel() for i in (1,2)])
        print(f"{action:4} mean={values.mean():.2f} std={values.std():.2f} "
              f"p99_step={np.percentile(gradients,99):.2f} steps_over_30={(gradients>30).sum()} "
              f"frame_delta={np.abs(np.diff(values,axis=0)).mean():.2f} "
              f"bright_retained={retained}/{count} bright_shift={shift} "
              f"paired_mae={np.abs(values-reference).mean():.2f}")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lace",action="store_true",help="Compare pale green highlights over the right boot")
    parser.add_argument("control",type=Path)
    parser.add_argument("trials",nargs="+",type=Path)
    args=parser.parse_args()
    directory=Path(__file__).resolve().parents[1]/"Saved/Screenshots/WindowsEditor"
    reference=capture(args.control,directory,args.lace)
    for log in [args.control,*args.trials]:
        print(log.stem)
        shots=capture(log,directory,args.lace)
        if args.lace:
            print(lace_change(shots,reference))
        else:
            describe(shots,reference)

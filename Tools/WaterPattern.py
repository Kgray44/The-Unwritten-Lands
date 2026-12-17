"""Compare Crosswind crops at the same FOV, orientation and resolution.

Supply the first ten native RGB screenshots in order, excluding the final
walk. The default crops are for the 1628x1062 seed 109 reference view.
Glare, projection, spray and phase affect every measurement. There is no
target score for a natural sea. Inspect moving views alongside the numbers.
"""
import argparse
import json
import numpy as np
if __package__:
    from .WindMotion import paths,pixels
else:
    from WindMotion import paths,pixels


def direction(a, step):
    # Average into blocks before differencing so subpixel glints do not
    # masquerade as long, high-contrast lines under decimation.
    if step<1:
        raise ValueError("Expected a positive block size")
    h,w=(dim//step for dim in a.shape)
    if min(h,w)<3:
        raise ValueError("Not enough data for directional comparison")
    coarse=a[:h*step,:w*step].reshape(h,step,w,step).mean(axis=(1,3))
    dy,dx=np.gradient(coarse)
    axial=(dx+1j*dy)**2
    energy=np.abs(axial).sum()
    return None if energy<1.e-8 else float(abs(axial.sum())/energy)


def audit(files):
    if len(files)!=10:
        raise ValueError("Expected ten Crosswind frames")
    stats={"bright_crest_columns":[],"bright_area":[],"near_rms":[]}
    steps=(2,8,18)
    for f in files:
        _,_,luma=pixels(f,(0.,0.,1.,1.),(1628,1062))
        region=luma[419:529,:]
        water=luma[542:852,8:588]
        stats["bright_crest_columns"].append((region>220).any(axis=0).mean())
        stats["bright_area"].append((region>220).mean())
        stats["near_rms"].append(water.std())
        for step in steps:
            value=direction(water,step)
            if value is None:
                raise ValueError(f"Flat water crop in {f}")
            stats.setdefault(f"direction_{step}px",[]).append(value)
    return {k:dict(zip(("p10","median","p90"),np.percentile(v,(10,50,90)).tolist()))
            for k,v in stats.items()}


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("images",nargs="+")
    args=parser.parse_args()
    try:
        print(json.dumps(audit(paths(args.images)),indent=2,allow_nan=False))
    except (ValueError,OSError) as exc:
        parser.error(str(exc))

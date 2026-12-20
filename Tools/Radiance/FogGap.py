"""Small canopy shadow response model. Never sets renderer variables.

One horizontal row at a fixed depth. A finite solar disk seen through an
opening between two spruces. No multiple scattering, Z integration, shadow
map filtering, camera parallax, light units or adaptive exposure.
"""
from math import ceil, log, radians, tan
import numpy as np

import SpruceMotion as spruce


def disk(x):
    """Area fraction left of x on a unit solar disk."""
    t = np.clip(x,-1.,1.)
    return .5+(np.arcsin(t)+t*np.sqrt(1-t*t))/np.pi


def through(x, left, right, radius):
    if radius <= 0:
        raise ValueError("positive solar radius required")
    return np.maximum(0., disk((right-x)/radius)-disk((left-x)/radius))


def jitter(frames):
    # X component of the installed Halton offset, unknown start phase.
    n = np.asarray(frames) & 1023
    return sum(((n >> i) & 1)*2.**(-i-1) for i in range(10))


def history(samples, weight, reset):
    if not 0 <= weight < 1 or len(samples) != len(reset) or not len(samples):
        raise ValueError("invalid history")
    output = np.array(samples,dtype=float)
    for i in range(1,len(samples)):
        if not reset[i]:
            output[i] += weight*(output[i-1]-output[i])
    return output


def opening(plant, hz, gap=10.):
    # Two hypothetical neighbouring tips. Zero the first offset of each to
    # set a controlled starting gap. Never infer this opening from tree IDs.
    clock, mid = spruce.scenario(hz,"rise")
    tip = int(np.argmax(plant[0][:,2]))
    def edge(x, phase):
        d = spruce.displacement(plant,clock,mid,centre=(x,-970.),random=phase)[:,tip,0]
        return d-d[0]
    return edge(1340.,.37)-gap/2, edge(1740.,.83)+gap/2


def trial(edges, width, weight, depth=1200., grid=8, starts=(0,71,255,501)):
    """Mean absolute visibility errors and static jitter in a fixed 90 cm row."""
    left, right = (q[:,None] for q in edges)
    pitch = 2*grid*depth/width
    x = np.arange(-45.,45.,pitch) + pitch/2
    radius = 600.*tan(radians(.5357/2))
    offsets = ((np.arange(96)+.5)/96.-.5)*pitch
    reference = through(x[:,None]+offsets,left[:,:,None],right[:,:,None],radius).mean(axis=-1)
    active = reference.max(axis=0) > .001
    if not np.any(active):
        raise ValueError("no illuminated cell")
    frames = np.arange(len(left))
    static_noise, errors, leakage = [], [], []
    for phase in starts:
        sample = x+(jitter(frames+phase)[:,None]-.5)*pitch
        # Each row is a normalized direct-light fraction. Exposure is held
        # constant. Discard 48 frames of warm-up from both measurements.
        def filtered(a,b):
            return history(through(sample,a,b,radius),weight,frames==0)[48:]
        held = filtered(left[0],right[0])
        delta = filtered(left,right) - reference[48:]
        errors.extend(abs(delta[:,active]).ravel())
        static_noise.append(np.std(held,axis=0).max())
        leakage.extend(delta[reference[48:]<.001])
    return dict(pitch_cm=pitch,mae=float(np.mean(errors)),p95=float(np.percentile(errors,95)),
                closed_max=float(max(leakage,default=0.)),static_sd=float(max(static_noise)))


if __name__ == "__main__":
    plant = spruce.spire()
    for hz in (24,60):
        edges = opening(plant,hz)
        gap = edges[1]-edges[0]
        print("Hz",hz,"opening range cm",round(gap.min(),2),round(gap.max(),2))
        for width in (1280,2560):
            for w in (.90,.80,.65):
                result = trial(edges,width,w)
                print(width,w,"step to 10% ms",round(1000*ceil(log(.1)/log(w))/hz,1),
                      {k:round(v,4) for k,v in result.items()})

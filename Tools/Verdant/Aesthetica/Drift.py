"""Original metric, seamless ground fields for oblique and distant views."""
from hashlib import sha256
import json
import struct

import numpy as np

if __package__:
    from .Bake import DEST
else:
    from Bake import DEST


SIZE, SPAN, SEED = 512, 153.6, 630781


def maps():
    """Shape continuous spectra in cycles/m, then stretch and divert patches.

    The slow component varies mineral and organic pigmentation. Transport
    forms broken swales within that pattern. Store actual centred differences
    of the combined (metres) profile, never lit colour or an AO shadow.
    """
    rng = np.random.Generator(np.random.PCG64(SEED))
    fy, fx = np.meshgrid(np.fft.fftfreq(SIZE, SPAN/SIZE),
                         np.fft.rfftfreq(SIZE, SPAN/SIZE), indexing="ij")
    y, x = np.indices((SIZE,SIZE),dtype=float)

    def band(length, width=.54, skew=0.):
        f = np.hypot(fx+skew*fy,fy)
        k = np.exp(-.5*(np.log(np.maximum(.00001,length*f))/width)**2)
        k[0,0] = 0.
        z = np.fft.irfft2(np.fft.rfft2(rng.standard_normal(x.shape))*k)
        return z/z.std()

    def bend(z, dx, dy):
        u, v = x+dx*SIZE/SPAN, y+dy*SIZE/SPAN
        i, j = np.floor(u).astype(int), np.floor(v).astype(int)
        a, b = u-i, v-j
        m, n = (i+1)%SIZE, (j+1)%SIZE
        i, j = i%SIZE, j%SIZE
        return (1-b)*(z[j,i]*(1-a)+z[j,m]*a)+b*(z[n,i]*(1-a)+z[n,m]*a)

    # Long shallow folds, with shorter and less coherent fringes.
    dx = 1.28*band(33.)+.22*band(8.2)
    dy = .83*band(28.)+.17*band(7.4)
    stain = bend(band(18.,.72)+.24*band(5.1),dx,dy)
    flow = bend(band(3.6,.60,.57),dx,dy)
    grain = band(1.65,.47,-.44)
    pigment = .44*np.tanh(.52*stain)
    relief = .42*np.tanh(.53*(flow+.43*grain-.32*np.maximum(stain,0.)))
    relief -= np.mean(relief)
    height = .031*pigment+.017*relief

    def tilt(axis):
        return (np.roll(height,-1,axis)-np.roll(height,1,axis))*(.5*SIZE/SPAN)

    # BA use [-.05,.05] slopes, equivalent to +/-50 mm per metre.
    values = np.dstack((pigment,relief,10.*tilt(1),10.*tilt(0)))
    if np.max(np.abs(values))>=.5:
        raise ValueError("field range")
    return np.rint(255*(.5+values)).astype(np.uint8)


def bake():
    folder = DEST/"Drift"
    rgba = maps()
    path = folder/"T_Drift_Field.tga"
    payload = struct.pack("<BBB9xHHBB",0,0,2,SIZE,SIZE,32,40)+rgba[:,:,[2,1,0,3]].tobytes()
    data = dict(name=path.name,seed=SEED,size_px=SIZE,width_mm=SPAN*1000,
                bytes=len(payload),sha256=sha256(payload).hexdigest())
    folder.mkdir(exist_ok=False,parents=True)
    with path.open("xb") as handle:
        handle.write(payload)
    with (folder/"bake.json").open("x",encoding="utf-8",newline="\n") as handle:
        handle.write(json.dumps(data,indent=2)+"\n")
    print(json.dumps(data))


if __name__=="__main__":
    bake()

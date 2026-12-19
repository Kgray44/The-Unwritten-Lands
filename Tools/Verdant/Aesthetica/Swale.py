"""Short turf ridges and shallow hollows at landscape scale.

Maintain Drift's field diameter, coarse pigment, bank inputs and runtime
sampling cost. Source profile in metres. Store local slope, never light.
"""
from hashlib import sha256
import json
from pathlib import Path
import struct

import numpy as np

if __package__:
    from . import Drift
else:
    import Drift

SIZE,SPAN=Drift.SIZE,Drift.SPAN
SEED=176904
DECODE=.80
SCALE=(.057,.196)


def maps():
    # Reuse the registered mineral swales. Erode their flanks into
    # irregularly connected dry rims and rougher, interrupted shelves.
    prior=Drift.maps()[:,:,:2]/255.-.5
    rng=np.random.Generator(np.random.PCG64(SEED))
    fy,fx=np.meshgrid(np.fft.fftfreq(SIZE,SPAN/SIZE),np.fft.rfftfreq(SIZE,SPAN/SIZE),indexing="ij")

    def process(length,width,skew,aspect):
        freq=np.hypot(fx+skew*fy,fy*aspect)
        shape=np.exp(-.5*(np.log(np.maximum(.00001,length*freq))/width)**2)
        shape[0,0]=0.
        white=rng.normal(size=(SIZE,SIZE))
        band=np.fft.irfft2(np.fft.rfft2(white)*shape)
        return band/band.std()

    patches,profile=prior.transpose(2,0,1)
    shelf=process(1.85,.44,-.4,1.27)
    tussock=process(1.01,.39,.21,.87)
    scatter=process(.828,.37,-.29,1.04)
    bare=.5+.5*np.tanh(.81*process(8.7,.62,.38,.82)+2.24*patches)
    broken=.42*shelf+.33*scatter+(.26+.27*bare)*tussock
    mineral=.448*np.tanh(.97*(3.3*profile+broken))
    mineral-=np.mean(mineral)
    height=SCALE[0]*patches+SCALE[1]*mineral

    def tilt(axis):
        return (np.roll(height,-1,axis)-np.roll(height,1,axis))*(.5*SIZE/SPAN)

    slope=np.stack((tilt(1),tilt(0)),axis=2)
    packed=np.dstack((patches,mineral,slope/DECODE))
    if np.max(np.abs(packed))>=.5:
        raise ValueError("Height or slope outside the texture range")
    return np.rint(255.*(.5+packed)).astype(np.uint8)


def bake():
    folder=Drift.DEST/"Swale"
    if folder.exists():
        raise FileExistsError(folder)
    pixels=maps()
    data=struct.pack("<BBB9xHHBB",0,0,2,SIZE,SIZE,32,40)+pixels[:,:,[2,1,0,3]].tobytes()
    name="T_Swale_Field.tga"
    info={"origin":"The Unwritten Lands original V4 worn turf relief",
          "seed":SEED,"name":name,"size_px":SIZE,"width_mm":SPAN*1000,
          "height_m":SCALE,"slope_decode":DECODE,"numpy":np.__version__,
          "bytes":len(data),"sha256":sha256(data).hexdigest(),
          "sources":{p.name:sha256(p.read_bytes().replace(b"\r",b"")).hexdigest()
                     for p in (Path(__file__),Path(Drift.__file__))}}
    folder.mkdir(exist_ok=False,parents=True)
    with (folder/name).open("xb") as f:
        f.write(data)
    with (folder/"bake.json").open("x",encoding="utf-8",newline="\n") as f:
        f.write(json.dumps(info,indent=2)+"\n")
    print(json.dumps(info))


if __name__=="__main__":
    bake()

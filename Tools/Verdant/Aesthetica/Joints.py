"""Original periodic rock section between the fine grain and 24 m Escarpment.

All distances in metres. The longest cuts follow bedding. Shorter ones
start on them and stop inside the slab, leaving unbroken weathered areas.
"""
from hashlib import sha256
import json
from pathlib import Path
import struct
import numpy as np

if __package__:
    from . import Bake
else:
    import Bake

SEED = 410663
N, SPAN = 2048, 12.8
PITCH = SPAN/N
NAME = "T_Fracture_Field.tga"


class Strip(Bake.Tile):
    """Repeat the same noise lattices across bounded rows of the tile."""
    def __init__(self, row):
        self.rng = np.random.Generator(np.random.PCG64(SEED))
        self.v,self.u = np.indices((128,N),dtype=np.float32)
        self.u = (self.u+.5)/N
        self.v = (self.v+row+.5)/N


def host(row):
    t = Strip(row)
    f = t.noise
    # Weak shale beds part before the stronger quartz inclusions.
    matrix, weather, rust = f(6,9), f(13,16), f(21,24)
    u = t.u+.0072*f(6,7)+.0013*f(39,61)
    v = t.v+.0094*f(5,6)+.0023*rust+.0007*f(89,64)
    layer = .68*f(12,48,u,v)+.32*f(36,143,u,v)
    split = .59*f(48,65)+.41*f(118,133)
    lath = f(78,249,u,v)
    grit = .65*f(351,482)+.35*f(779,808)
    chips = np.tanh(3.4*(split+.33*lath+.23*grit))
    veins = Bake.smooth(.33,.75,layer-.22*weather+.18*lath+.21*grit)
    erosion = Bake.smooth(-.44,.51,weather+.56*rust)
    height = (.046*matrix+.025*weather+.012*rust+(.017+.017*erosion)*np.tanh(2.4*layer)
              +.006*chips+.003*lath+.003*grit+.004*veins)
    tone = (.468+.159*matrix+.113*weather+.127*rust+.12*layer+.066*chips
            +.066*lath+.11*grit+.195*veins)
    warp = .027*f(21,39)+.013*split+.0038*chips+.002*grit
    return height, tone, warp, erosion


def cuts():
    rng = np.random.default_rng(SEED+1)
    r = rng.uniform
    for _ in range(72):
        x,y = r(0.,SPAN,2)
        angle = r(-.21,.16)
        length, radius = r(.81,3.85), r(.045,.147)
        yield x,y,angle,length,radius,r(.45,1.)
        # Open joints fan out from a parting. Many die early, a few
        # meet a neighbouring bed. The diagonal fracture family is rarer.
        for _ in range(rng.integers(1,5)):
            s = length*r(-.39,.39)
            turn = angle+r(1.19,1.83)+(0. if r()<.5 else np.pi)
            span = r(.24,1.71)
            a = x+s*np.cos(angle)+.42*span*np.cos(turn)
            b = y+s*np.sin(angle)+.42*span*np.sin(turn)
            yield a,b,turn,span,r(.021,.085),r(.42,.89)
    for _ in range(136):
        yield *r(0.,SPAN,2),r(-1.,1.),r(.12,.71),r(.014,.043),r(.32,.68)


def section():
    z, pigment, warp, erosion = np.empty((4,N,N),np.float32)
    for row in range(0,N,128):
        sl = slice(row,row+128)
        z[sl],pigment[sl],warp[sl],erosion[sl] = host(row)
    depth, rim = np.zeros_like(z), np.zeros_like(z)
    for x,y,angle,length,radius,force in cuts():
        c,s = np.cos(angle),np.sin(angle)
        # Window in unwrapped metres. Wrap only the field indices. The
        # extra skirt includes the full width of every displaced shoulder.
        reach = radius*2.6+.08
        dx,dy = abs(c)*length*.5+reach,abs(s)*length*.5+reach
        i = np.arange(np.floor((x-dx)/PITCH),np.ceil((x+dx)/PITCH),dtype=int)
        j = np.arange(np.floor((y-dy)/PITCH),np.ceil((y+dy)/PITCH),dtype=int)
        ij = np.ix_(j%N,i%N)
        a,b = (i+.5)*PITCH-x,(j[:,None]+.5)*PITCH-y
        along = (c*a+s*b)/length
        taper = 1.-Bake.smooth(.19,.50,np.abs(along))
        profile = (-s*a+c*b+warp[ij]+.22*radius*np.sin(11*along))/(radius*(.36+.64*taper))
        strength = force*taper*(.57+.43*erosion[ij])
        gap = np.abs(profile)
        notch = strength*(.60*(1.-Bake.smooth(.04,.56,gap))+.4*(1.-Bake.smooth(.2,1.9,gap)))
        lip = strength*(1.-Bake.smooth(.1,1.16,np.abs(profile-.94)))
        # Do not sum holes at intersections or light one side of a crack.
        depth[ij] = np.maximum(depth[ij],notch)
        rim[ij] = np.maximum(rim[ij],lip)
    z += .027*rim-.083*depth
    pigment += .082*rim-.53*depth
    return z,Bake.sat(pigment)


def pack(z,pigment):
    du,dv = [(np.roll(z,-1,k)-np.roll(z,1,k))/(2*PITCH) for k in (1,0)]
    inv = 1./np.sqrt(1.+du*du+dv*dv)
    # Hemispherical visibility from the bent surface, not a baked sun.
    lost = np.zeros_like(z)
    for dx,dy in ((1,0),(0,1),(-1,0),(0,-1),(1,1),(1,-1),(-1,1),(-1,-1)):
        horizon = 0.
        for r in (2,7,21,56):
            rise = (np.roll(z,(-dy*r,-dx*r),(0,1))-z)/(PITCH*r)
            horizon = np.maximum(horizon,(rise-dx*du-dy*dv)*inv/(dx*dx+dy*dy)**.5)
        lost += horizon/np.sqrt(1.+horizon*horizon)
    visibility = np.clip(1.-.108*lost,.36,1.)
    rgba = np.stack((.5-.5*du*inv,.5-.5*dv*inv,pigment,visibility),axis=-1)
    if not np.isfinite(rgba).all():
        raise ValueError("Invalid fracture field")
    return np.rint(255.*rgba).astype(np.uint8)


def bake():
    folder = Bake.DEST/"Fracture"
    folder.mkdir(parents=True,exist_ok=False)
    height, pigment = section()
    rgba = pack(height,pigment)
    data = struct.pack("<BBB9xHHBB",0,0,2,N,N,32,40)+rgba[:,:,[2,1,0,3]].tobytes()
    with (folder/NAME).open("xb") as f:
        f.write(data)
    info = {"name":NAME,"seed":SEED,"size_px":N,"width_m":SPAN,"numpy":np.__version__,
            "fields":["unit normal X","unit normal Y","linear mineral value","ambient visibility"],
            "origin":"The Unwritten Lands original V4 periodic sections and tapered fracture segments",
            "bytes":len(data),"sha256":sha256(data).hexdigest(),
            "sources":{p.name:sha256(p.read_bytes().replace(b"\r",b"")).hexdigest()
                       for p in (Path(__file__),Path(Bake.__file__))}}
    with (folder/"bake.json").open("x",encoding="utf-8") as f:
        f.write(json.dumps(info,indent=2)+"\n")
    print(json.dumps(info))
    print("relief m",np.percentile(height,[5,50,95]),"channels",np.percentile(rgba,[5,50,95],axis=(0,1)))


if __name__=="__main__":
    bake()

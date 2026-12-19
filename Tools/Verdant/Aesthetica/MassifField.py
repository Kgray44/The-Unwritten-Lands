"""Original dry cliff section in metres. Periodic source, no light or shadows baked in."""
from hashlib import sha256
import json
from pathlib import Path
import struct

import numpy as np

if __package__:
    from . import Bake
else:
    import Bake

SEED = 295041
WIDTH = 48.
NAME = "T_Massif_Field.tga"
# Four major units. The thinner beds pinch out along their strike.
UNITS = (11.,13.,10.,14.)


def divide(s,lengths,levels,radius):
    """Unequal beds with a continuous chamfer and a distance to the nearest joint."""
    cuts = np.cumsum(np.r_[0.,lengths]).astype(np.float32)
    assert abs(cuts[-1]-WIDTH)<1.e-4
    cuts[-1] = WIDTH
    v = (s%WIDTH).astype(np.float32)
    k = np.searchsorted(cuts[1:-1],v,side="right")
    gap = v-cuts[k]
    left = gap < (cuts[k+1]-v)
    delta = np.where(left,gap,v-cuts[k+1])
    adj = (k+np.where(left,-1,1))%len(levels)
    a = np.asarray(levels,np.float32)
    edge = 1.-Bake.smooth(0.,radius,abs(delta))
    return Bake.mix(a[k],a[adj],.5*edge),abs(delta),a[k]-a[adj]


def section(tile):
    f,rand = tile.noise,tile.rng.uniform
    smooth = Bake.smooth
    def intervals(count):
        widths = rand(.42,1.62,count)
        return widths*(WIDTH/widths.sum())

    u,v = tile.u,tile.v
    # Two joint populations. Shear planes turn and die in the hard units.
    # The displaced bed interface stays continuous even at the texture seam.
    broad = f(4,4)
    erosion = f(8,6)
    rock = f(12,9)
    flakes = .64*f(53,68)+.36*f(136,123)
    small = .54*f(94,122)+.46*f(272,231)
    j = WIDTH*u+1.75*f(3,3)+.73*rock+.22*f(27,19)+.092*flakes
    slip,gap,offset = divide(j,intervals(9),rand(-1.,1.,9),.29)
    active = smooth(-.51,.42,.81*erosion+.56*f(9,11)-.37*broad)
    joint = active*(1.-smooth(.02,.36+.15*active,gap))*smooth(.05,.7,abs(offset))
    bed = WIDTH*v+.82*f(4,3)+.19*f(13,11)+.12*flakes+.039*small+.63*slip*active
    mass,depth,_ = divide(bed,UNITS,[-.63,.48,-.38,.75],.55)
    # Open ledges and broken, slightly inclined shelves. The close rock
    # fields already provide individual grains. Model metre-scale spalls.
    hard = smooth(-.87,.76,mass+.62*rock+.41*broad)
    breakage = smooth(-.54,.78,.71*f(8,9)-.46*broad+.56*rock+.43*flakes)
    ledge = (1.-smooth(.025,.41+.38*breakage,depth))*(.27+.73*breakage)
    sh = j+1.46*f(4,3)+.61*f(7,7)-.39*erosion
    wedge,side,_ = divide(sh,intervals(15),rand(-1.,1.,15),.23)
    split = (1.-smooth(.016,.19,side))*breakage*hard
    height = bed+.66*erosion+.28*wedge+.15*rock
    beds,diff,throw = divide(height,intervals(29),rand(-1.,1.,29),.205)
    part = (1.-smooth(.008,.155,diff))*smooth(.09,.76,abs(throw))*(.18+.82*breakage)
    strike = f(12,96,u,height/WIDTH)
    chip = f(33,41)+.38*flakes
    loss = .40*joint+.315*ledge+.136*part+.214*split
    relief = (.41*mass+.38*slip*active+.263*wedge*breakage+.17*beds*(.27+.73*hard)
              +.28*broad+.154*rock+.075*chip+.043*strike+.021*small-loss)
    # Relative reflectance and weathering, independent of the incident sun.
    tone = (.5+.158*mass+.163*slip*active+.116*rock+.103*wedge*breakage
            +.104*beds*(.38+.62*hard)+.082*broad+.042*strike+.034*chip+.019*small
            -.24*part-.18*joint-.13*split-.16*ledge)
    return relief,Bake.sat(tone)


def pack(height,tone):
    """Central derivatives with a symmetric local horizon for indirect light."""
    pitch = WIDTH/len(height)
    du,dv = [(np.roll(height,-1,k)-np.roll(height,1,k))/(2.*pitch) for k in (1,0)]
    inv = 1./np.sqrt(1.+du*du+dv*dv)
    horizon = np.zeros_like(height)
    for x,y in ((1,0),(1,1),(0,1),(-1,1),(-1,0),(-1,-1),(0,-1),(1,-1)):
        high = 0.
        for r in (2,6,15,39):
            rise = (np.roll(height,(-y*r,-x*r),(0,1))-height)/(pitch*r)
            high = np.maximum(high,(rise-x*du-y*dv)*inv/np.sqrt(float(x*x+y*y)))
        horizon += high/np.sqrt(1.+high*high)
    ao = np.clip(1.-.117*horizon,.40,1.)
    out = np.stack((.5-.5*du*inv,.5-.5*dv*inv,tone,ao),axis=-1)
    if not np.isfinite(out).all() or abs(height).max()>2.:
        raise ValueError("Cliff section out of range")
    return np.rint(255*out).astype(np.uint8)


def bake():
    out = Bake.DEST/"Massif"
    if out.exists():
        raise FileExistsError(out)
    tile = Bake.Tile(SEED)
    height,tone = section(tile)
    rgba = pack(height,tone)
    data = struct.pack("<BBB9xHHBB",0,0,2,tile.n,tile.n,32,40)+rgba[:,:,[2,1,0,3]].tobytes()
    details = dict(name=NAME,width_m=WIDTH,units_m=UNITS,size_px=tile.n,seed=SEED,numpy=np.__version__,
                   fields=["normal X","normal Y","relative mineral reflectance","ambient visibility"],
                   origin="The Unwritten Lands original V4 folded cliff section, no external content",
                   sources={p.name:sha256(p.read_bytes().replace(b"\r",b"")).hexdigest()
                            for p in (Path(__file__),Path(Bake.__file__))},
                   bytes=len(data),sha256=sha256(data).hexdigest())
    out.mkdir(parents=True,exist_ok=False)
    with (out/NAME).open("xb") as file:
        file.write(data)
    (out/"bake.json").write_text(json.dumps(details,indent=2)+"\n",encoding="utf-8")
    print(details)


if __name__=="__main__":
    bake()

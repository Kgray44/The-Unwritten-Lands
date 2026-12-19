"""Lamina. Original bedding for the 48 m Massif section, without a new shader."""
from hashlib import sha256
import json
from pathlib import Path
import struct

import numpy as np

if __package__:
    from . import Bake, MassifField as M
else:
    import Bake, MassifField as M

SEED = 634196
NAME = "T_Lamina_Field.tga"


def breaks(tile,weak,plane):
    # Local bevelled flakes and finite inclined joints. Neither family can
    # propagate the full height of a cliff. Work only within each footprint.
    n,rand = tile.n,tile.rng.uniform
    pitch = M.WIDTH/n
    shade = np.zeros((n,n),np.float32)
    lift = np.zeros_like(shade)
    for i in range(390):
        joint = i>=227
        x,y = rand(0.,n,2)
        a = rand(.33,1.76) if joint else rand(.38,2.85)
        b = rand(.085,.22) if joint else rand(.115,.54)
        angle = rand(-.34,.34)
        if joint:
            angle += tile.rng.choice([.83,1.37,2.04])
        c,s = np.cos(angle),np.sin(angle)
        r = int(np.ceil((a+b+.32)/pitch))
        assert 2*r<n
        ix = np.arange(int(x)-r,int(x)+r+1)
        iy = np.arange(int(y)-r,int(y)+r+1)
        patch = np.ix_(iy%n,ix%n)
        dx = (ix[None,:]+.5-x)*pitch
        dy = (iy[:,None]+.5-y)*pitch
        along = (dx*c+dy*s)/a
        across = (-dx*s+dy*c+.058*plane[patch]+rand(-.12,.12)*along**2)/b
        edge = 1.-Bake.smooth(.48,1.,abs(along))
        worn = (.22+.78*weak[patch])*edge
        if joint:
            notch = worn*(1.-Bake.smooth(.02,1.,abs(across)))
            lift[patch] -= rand(.012,.041)*notch
            shade[patch] -= .037*notch
        else:
            chip = worn*(1.-Bake.smooth(.29,1.,abs(across)+.22*along))
            step = rand(-.036,.054)
            lift[patch] += step*chip
            shade[patch] += (.63*step+rand(-.035,.035))*chip
    return lift,shade


def section(tile):
    """Broad weathering units, pinching-out thin beds, local broken ends."""
    f,rand = tile.noise,tile.rng.uniform
    u,v = tile.u,tile.v
    broad = f(4,3)
    bedrock = f(7,6)
    side = f(11,9)
    flakes = f(28,39)
    warp = .86*f(3,4)+.27*f(8,8)+.075*f(23,17)+.027*flakes
    p = M.WIDTH*v+warp
    # Preserve the major bed boundaries, dip and joint axes of the ground.
    # Intermittent ledges expose short segments only, with variable width.
    unit,dist,_ = M.divide(p,M.UNITS,[-.54,.63,-.38,.47],1.39)
    weak = Bake.smooth(-.64,.63,.73*bedrock+.52*side+.28*flakes-.33*unit)
    ledge = (1.-Bake.smooth(.06,.47+.49*weak,dist))*weak
    widths = rand(.48,1.78,32)
    layer = p+.29*f(6,9)+.092*f(17,28)
    stack,gap,jump = M.divide(layer,widths*(M.WIDTH/widths.sum()),rand(-1.,1.,32),.43)
    keep = Bake.smooth(-.39,.72,f(7,14,u,layer/M.WIDTH)+.31*side-.38*bedrock)
    seam = (1.-Bake.smooth(.015,.19,gap))*keep*Bake.smooth(.16,1.,abs(jump))
    lens = f(9,40,u,p/M.WIDTH)
    lamina = .62*f(18,88,u,p/M.WIDTH)+.38*f(37,132,u,layer/M.WIDTH)
    grit = f(66,71)
    lift,shade = breaks(tile,weak,flakes)
    # The cross joints taper within each patch. Mineral pockets follow
    # the broken tips instead of tracing a full contour along the bed.
    pocket = f(26,19)*(.35+.65*weak)
    h = (.145*unit+.122*broad+.073*bedrock+.044*side+.07*stack*keep-.068*ledge
         -.023*seam+.035*lens+.014*lamina+.016*flakes+.007*grit+1.6*lift+.038*pocket)
    # A local mineral value, with no illumination or directional darkening.
    tone = (.535+.105*unit+.084*broad+.048*bedrock+.052*side+.084*stack*keep-.071*ledge
            -.042*seam+.065*lens+.042*lamina+.032*flakes+.016*grit+1.3*shade+.078*pocket)
    return h,Bake.sat(tone)


def bake():
    out = Bake.DEST/"Lamina"
    out.mkdir(parents=True,exist_ok=False)
    height,tone = section(Bake.Tile(SEED))
    rgba = M.pack(height,tone)
    data = struct.pack("<BBB9xHHBB",0,0,2,Bake.SIZE,Bake.SIZE,32,40)+rgba[:,:,[2,1,0,3]].tobytes()
    details = dict(name=NAME,width_m=M.WIDTH,units_m=M.UNITS,size_px=Bake.SIZE,seed=SEED,numpy=np.__version__,
                   fields=["normal X","normal Y","relative mineral reflectance","ambient visibility"],
                   origin="The Unwritten Lands original V4 pinching beds and finite joint cuts. No external content.",
                   sources={p.name:sha256(p.read_bytes().replace(b"\r",b"")).hexdigest()
                            for p in (Path(__file__),Path(Bake.__file__),Path(M.__file__))},
                   bytes=len(data),sha256=sha256(data).hexdigest())
    with (out/NAME).open("xb") as file:
        file.write(data)
    (out/"bake.json").write_text(json.dumps(details,indent=2)+"\n",encoding="utf-8")
    print(details)


if __name__=="__main__":
    bake()

"""Original sorted shingle, fractured shells and cobbles in dry sand.

All source distances are millimetres. No directional illumination. Height
measures protrusion above the sand, so fines can bury individual crowns.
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

N,SPAN,SEED = 1024,3840.,184561
MM = SPAN/N
NAME = "T_Berm_Field.tga"
mix,smooth,sat = Bake.mix,Bake.smooth,Bake.sat


def build():
    t = Bake.Tile(SEED,N)
    rnd,noise = t.rng.uniform,t.noise
    fibre = .61*noise(52,118)+.33*noise(96,235)+.20*t.grains()
    grit = .43*noise(321)+.25*t.grains()
    # Incomplete sorted bands. Do not run parallel waves through the rock.
    y = t.v+.081*noise(3,2)+.029*noise(7,4)+.007*noise(21,9)
    band = .56*noise(4,14,t.u,y)+.39*noise(7,26,t.u,y)+.32*noise(8)
    salt = noise(24,61,t.u,y)
    line = smooth(.06,.49,band+.36*salt+.15*fibre)
    bed = 3.4*band+1.53*salt+1.26*fibre+.64*grit
    sand = .55+.073*band+.084*fibre+.098*grit-.177*line
    reach = sat(.42+.86*band+.44*salt+.21*noise(31))
    angle = .69*noise(5)+.32*noise(17)
    top = bed.copy()
    value = sand.copy()
    stats = {}
    for key,count,low,high in (("cobble",684,64.,227.),("shingle",4178,24.,94.),
                               ("chips",8410,10.,33.),("shell",1430,14.,51.)):
        placed = 0
        for _ in range(count):
            ix,iy = t.rng.integers(N,size=2)
            if rnd()>.082+.89*reach[iy,ix]:
                continue
            a = .5*(low+(high-low)*rnd()**1.36)
            b = a*rnd(.35,.96)
            theta = angle[iy,ix]+t.rng.normal(0.,.63 if a>31. else 1.03)
            c,s = np.cos(theta),np.sin(theta)
            coord = np.arange(int(-1.44*a/MM)-2,int(1.44*a/MM)+3)
            ij = np.ix_((coord+iy)%N,(coord+ix)%N)
            dx,dy = coord[None,:]*MM,coord[:,None]*MM
            u,v = (dx*c+dy*s)/a,(dy*c-dx*s)/b
            flake = fibre[ij]
            d = np.hypot(u+.115*v,v)
            if key=="shell":
                # Swept bivalve fragment with worn, broken radial ribs.
                edge = np.maximum.reduce([d,.63*u-.88*v+.43,-u+.63*v+.31,.27*u+v+.22])
                ribs = np.sin(12.*np.arctan2(v+.27,1.37+u))
                h = 2.1+3.9*sat(1.-d*d)+.73*ribs
                mineral = rnd(.67,.96)+.066*ribs
            else:
                # One face split by oblique bedding, another rounded in surf.
                # A single preferred direction is implausible for internal
                # cleavage in reworked debris. Allow angular blocks and
                # asymmetric fresh chips among the better rounded clasts.
                ca,sa = rnd(-.14,.14),rnd(-.21,.21)
                block = np.maximum(np.abs(u+ca*v),np.abs(v+sa*u))
                d = mix(d,block,rnd(.04,.90))
                if a>18.:
                    spin = rnd(0.,np.pi)
                    for arc in (spin,spin+2.23,spin+4.57):
                        cut = np.cos(arc)*u+np.sin(arc)*v+rnd(-.13,.41)
                        d = np.maximum(d,cut)
                edge = d+.087*flake+.066*salt[ij]+.037*grit[ij]
                rise = min(37.,b*rnd(.37,.93))
                cap = .89+ca*u+sa*v
                crest = np.minimum(cap,1.34*sat(1.-edge**2)**rnd(.42,.92))
                h = rise*crest+.52*flake
                # Different dark, ferrous and light grains, some veined.
                mineral = rnd(.18,.52) if rnd()<.83 else rnd(.47,.76)
                if a>22.:
                    direction = rnd(-np.pi,np.pi)
                    band = u*np.cos(direction)+v*np.sin(direction)+rnd(-.79,.79)
                    band += .146*salt[ij]+.058*flake
                    ledge = smooth(-.13,.08,band)
                    mineral = mineral+.066*ledge+.044*fibre[ij]+.036*salt[ij]
                    h -= ledge*rnd(0.,3.75)
                    if rnd()<.084:
                        seam = 1.-smooth(.01,.092,np.abs(band))
                        mineral += (.11+.18*sat(.62+fibre[ij]))*seam
            height = bed[iy,ix]+h-rnd(.4,2.1)
            valid = (edge<1.)&(height>top[ij])
            if not valid.any():
                continue
            weight = smooth(-.04,.07,1.-edge)*valid
            top[ij] = mix(top[ij],height,weight)
            value[ij] = mix(value[ij],mineral+.051*flake+.07*grit[ij],weight)
            placed += 1
        stats[key] = placed
    # Rounded buried edge. Keep the small profile in linear height units
    # for low mip relief, with a separate diffuse mineral response.
    z = top*.62
    for d in (-1,1):
        for k in (0,1):
            z += np.roll(top,d,k)*.095
    du,dv = [(np.roll(z,-1,k)-np.roll(z,1,k))/(2.*MM) for k in (1,0)]
    inv = .5/np.sqrt(1.+du*du+dv*dv)
    pack = np.stack((.5-du*inv,.5-dv*inv,value,(z-bed)/52.),axis=-1)
    if not np.isfinite(pack).all() or np.max(pack[:,:,3])>=1.:
        raise ValueError("Berm range")
    return np.rint(255.*sat(pack)).astype(np.uint8),stats


def bake():
    folder = Bake.DEST/"Berm"
    if folder.exists():
        raise FileExistsError(folder)
    rgba,stats = build()
    data = struct.pack("<BBB9xHHBB",0,0,2,N,N,32,40)+rgba[:,:,[2,1,0,3]].tobytes()
    info = {"name":NAME,"seed":SEED,"size_px":N,"width_mm":SPAN,"numpy":np.__version__,
            "fields":["unit normal X","unit normal Y","linear mineral value","exposed height 0..52 mm"],
            "origin":"The Unwritten Lands original V4 tilted cobbles, washed sand and broken shells",
            "profiles":stats,"bytes":len(data),"sha256":sha256(data).hexdigest(),
            "sources":{p.name:sha256(p.read_bytes().replace(b"\r",b"")).hexdigest()
                       for p in (Path(__file__),Path(Bake.__file__))}}
    folder.mkdir(parents=True,exist_ok=False)
    with (folder/NAME).open("xb") as f:
        f.write(data)
    with (folder/"bake.json").open("x",encoding="utf-8") as f:
        f.write(json.dumps(info,indent=2)+"\n")
    print(json.dumps(info))
    print("channels p05/50/95",np.percentile(rgba,[5,50,95],axis=(0,1)))


if __name__=="__main__":
    bake()

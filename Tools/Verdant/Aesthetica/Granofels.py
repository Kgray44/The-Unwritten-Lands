"""Granofels. Original fine-grained stone for overlapping cliff projections.

Weathered quartz and feldspar, cavities, mineral aggregates and flaking.
The larger joints and bedding are supplied separately by the terrain.
No camera data or baked illumination. All recipe lengths are in mm.
"""
from hashlib import sha256
import json
from pathlib import Path

import numpy as np

if __package__:
    from . import Bake
else:
    import Bake

SEED = 385921
KINDS = (
    ("flake",298,(23.,124.),(.22,.79)),
    ("lens",133,(16.,105.),(.06,.35)),
    ("grain",3950,(3.1,16.4),(.36,.88)),
    ("pore",2718,(2.3,12.5),(.51,.95)),
)


def mineral(tile):
    noise,rng = tile.noise,tile.rng
    blend,smooth,sat = Bake.mix,Bake.smooth,Bake.sat
    # Break grain orientation within the patch. No long foliation or second
    # joint family crossing the large courses in the parent cliff material.
    u = tile.u+.006*noise(9,8)+.0019*noise(38)
    v = tile.v+.008*noise(8,11)+.0011*noise(49)
    host = .57*noise(14,18,u,v)+.43*noise(31,27,u,v)
    matrix = .58*noise(47,45,u,v)+.42*noise(79,114,u,v)
    weather = smooth(-.52,.64,noise(7,9)-.31*host+.24*matrix)
    iron = smooth(.08,.85,.53*noise(13,11)+.46*noise(36)+.14*matrix+.28*weather)
    sand = .57*noise(132,119,u,v)+.43*noise(243,272)
    grit = .55*noise(481)+.28*tile.grains()
    quartz = smooth(.31,.81,.62*matrix+.36*sand+.49*grit+.16*host)
    mica = smooth(.26,.75,-.52*sand+.42*grit-.36*matrix)
    body = .48*noise(6,7,u,v)+.52*host
    z = (4.9*body+1.47*matrix+.72*sand+.57*grit+.68*quartz-.26*mica)
    value = .131+.027*host+.039*matrix+.042*sand+.041*grit+.041*quartz-.044*mica
    rough = .608+.136*weather+.073*sand+.072*grit-.13*quartz-.104*mica
    r = rng.uniform
    stats = {}
    for kind,count,lengths,aspect in KINDS:
        used = 0
        for _ in range(count):
            ix,iy = rng.integers(0,tile.n,2)
            if kind=="pore" and weather[iy,ix]<r(.1,.85):
                continue
            a = .5*r(*lengths)
            b = max(tile.mm,a*r(*aspect))
            angle = r(0.,np.pi)
            c,s = np.cos(angle),np.sin(angle)
            radius = int(np.ceil((1.52*a+3.)/tile.mm))
            offsets = np.arange(-radius,radius+1)
            ij = np.ix_((iy+offsets)%tile.n,(ix+offsets)%tile.n)
            x = (c*offsets[None,:]+s*offsets[:,None])*(tile.mm/a)
            y = (c*offsets[:,None]-s*offsets[None,:])*(tile.mm/b)
            stone = sand[ij]
            dust = grit[ij]
            # Angular shear lips meet the parent at several distinct planes.
            # The pinched lens is truncated by small overlying flakes.
            if kind=="lens":
                y += .17*matrix[ij]+.21*stone+r(-.35,.35)*x*x
            edge = np.maximum(np.hypot(x,y),np.abs(.72*x+.83*y+r(-.27,.27)))
            edge += .132*stone+.08*dust
            w = (1.-smooth(.71,1.13,edge))*(1.-smooth(1.26,1.46,np.hypot(x,y)))
            if kind=="flake":
                taper = sat(.65+.48*x+.18*y)
                face = r(-.61,.61)
                step = r(.74,4.8)*taper*(1. if face>0 else -1.)
                amount = .48+.49*taper
                tint = .133+.063*face+.041*dust+.026*stone
                # Broken facets and protected hollows weather at different
                # rates. An open rim never bakes an incident light direction.
                lip = smooth(.57,.88,edge)*w*taper
                z[ij] += step*w-1.16*lip
                rough[ij] += lip*.095-amount*w*r(.003,.112)
                value[ij] = blend(value[ij],tint,w*amount)
            elif kind=="pore":
                z[ij] -= w*min(b*.82,r(.67,2.8))
                value[ij] *= 1.-w*r(.07,.29)
                rough[ij] += w*.097
            else:
                clear = kind=="lens" or rng.random()<.57
                tint = r(.154,.254) if clear else r(.045,.106)
                z[ij] += w*r(.17,1.36)*(.92+.21*stone)
                rough[ij] -= w*r(.07,.18)
                value[ij] = blend(value[ij],tint+.034*dust+.025*stone,w*.82)
            used += 1
        stats[kind] = used
    diffuse = Bake.colour([.985,1.,1.008],[1.195,.919,.694],iron)
    diffuse *= np.clip(value,.034,.293)[:,:,None]
    # A 1.25 mm radius bevel keeps sharp edges stable when seen in relief.
    z = .68*z+.08*sum(np.roll(z,i,axis) for i in (-1,1) for axis in (0,1))
    if np.max(abs(z))>=16. or not np.isfinite(diffuse).all():
        raise ValueError("Metric or albedo range")
    return (diffuse,z,rough),stats


def bake():
    out = Bake.DEST/"Granofels"
    if out.exists():
        raise FileExistsError(out)
    tile = Bake.Tile(SEED)
    values,stats = mineral(tile)
    info = {"origin":"The Unwritten Lands original V4 weathered quartz and feldspar",
            "size_px":tile.n,"width_mm":Bake.WIDTH,"numpy":np.__version__,
            "seed":SEED,"inclusions":stats,"files":{},
            "sources":{p.name:sha256(p.read_bytes().replace(b"\r",b"")).hexdigest()
                       for p in (Path(__file__),Path(Bake.__file__))}}
    maps = Bake.pack(tile,*values)
    out.mkdir(parents=True,exist_ok=False)
    for channel,pixels in maps.items():
        name = "T_Granofels_"+channel+".tga"
        data = Bake.tga(pixels)
        with (out/name).open("xb") as f:
            f.write(data)
        info["files"][name] = {"bytes":len(data),"sha256":sha256(data).hexdigest()}
    with (out/"bake.json").open("x",encoding="utf-8") as f:
        f.write(json.dumps(info,indent=2)+"\n")
    print(json.dumps(info))


if __name__=="__main__":
    bake()

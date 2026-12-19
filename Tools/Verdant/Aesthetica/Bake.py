"""Original periodic height fields for Windward. Offline only, no scans or lighting input.

Run with Python + NumPy, outside the editor. The editor needs only the baked
TGA files. Units inside this module are mm except for normalized tile UVs.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import numpy as np

SIZE, WIDTH = 1024, 1280
DEST = Path(__file__).resolve().parents[3] / "Tests/Verdant/Aesthetica/Generated"
SEEDS = {"Gneiss": 61423, "Duff": 41707}


def sat(x):
    return np.clip(x, 0, 1)


def smooth(a, b, x):
    t = sat((x - a) / (b - a))
    return t*t*(3 - 2*t)


def mix(a, b, t):
    return a + (b-a)*t


def colour(a, b, t):
    return mix(np.array(a, np.float32), np.array(b, np.float32), t[..., None])


class Tile:
    def __init__(self, seed, n=SIZE):
        self.rng = np.random.Generator(np.random.PCG64(seed))
        self.n = n
        self.mm = WIDTH / n
        self.v, self.u = (np.indices((n, n), dtype=np.float32) + .5) / n

    def noise(self, nx, ny=None, u=None, v=None):
        """C1 periodic lattice. Non-square frequencies model oriented fabric."""
        ny = ny or nx
        cells = self.rng.random((ny, nx), dtype=np.float32)*2 - 1
        x = (self.u if u is None else u)*nx
        y = (self.v if v is None else v)*ny
        i, j = np.floor(x).astype(np.int32), np.floor(y).astype(np.int32)
        tx = smooth(0, 1, x - i.astype(np.float32))
        ty = smooth(0, 1, y - j.astype(np.float32))
        i, j = i % nx, j % ny
        k, l = (i+1) % nx, (j+1) % ny
        return mix(mix(cells[j, i], cells[j, k], tx),
                   mix(cells[l, i], cells[l, k], tx), ty)

    def grains(self):
        return self.rng.standard_normal((self.n, self.n), dtype=np.float32)

    def gneiss(self):
        # Foliation is folded and locally split. Secondary joints stop inside
        # stronger beds. Some are filled with light quartz, others opened.
        f = self.noise
        slow, mid, chip = f(4), f(19), f(84)
        grit = .52*f(161) + .34*f(357) + .19*self.grains()
        bend = .034*f(3) + .014*f(7) + .004*f(23) + .0013*chip
        u, v = self.u, self.v + bend
        band = .62*f(6, 24, u, v) + .38*f(14, 78, u, v) + .18*f(35, 214, u, v)
        mica = .33*f(42, 313, u, v) + .32*f(340) + .24*self.grains()
        light = smooth(-.50, .57, .91*band + .47*slow + .23*mid + .55*mica)
        fracture = np.zeros_like(u)
        slip = np.zeros_like(u)
        for a, b, depth in [(1, 5, 1.), (3, -1, .86), (8, 2, .48), (-2, 12, .38)]:
            # Distances in mm, with discontinuous plate offsets eased only
            # across the actual cut. Integer gradients wrap at all borders.
            phase = a*u + b*v + .11*f(5) + .059*f(15) + .023*f(48) + .011*grit
            phase = (phase + .5) % 1 - .5
            d = np.abs(phase)*WIDTH / (a*a + b*b)**.5
            weak = smooth(-.38, .40, f(4, 6) + .45*f(10) - .17*band)
            width = (4.3 + 2.4*mid + 1.3*chip)*depth
            cut = 1 - smooth(.18, 1.2, d / np.maximum(.8, width))
            edge = 1 - smooth(0, 1, d/(width*3 + 3))
            fracture = np.maximum(fracture, (.73*cut + .27*edge)*weak*depth)
            slip += np.tanh(phase*100)*edge*weak*depth
        vein = (1 - smooth(.002, .019, np.abs((u - 3*v + .055*mid + .5) % 1 - .5)))
        quartz = sat(vein*smooth(-.28, .36, slow + band + grit) + .64*smooth(.53, .91, mica))
        rust = smooth(.19, .68, .43*slow + .62*f(8) + .34*mid + .26*grit)
        colour_base = colour([.050, .055, .059], [.213, .203, .181], light)
        colour_base *= colour([.94, .98, 1.02], [1.23, .88, .64], rust)
        colour_base = mix(colour_base, [.37, .348, .309], quartz[..., None])
        colour_base *= (1 + .32*grit - .38*fracture)[..., None]
        height = (4.0*slow + 2.5*band + 1.46*mid + .68*chip + .5*grit
                  + .27*mica + 1.16*slip - 6.4*fracture + .63*quartz)
        rough = .71 + .082*grit + .072*chip + .11*fracture - .17*quartz - .09*light
        return colour_base, height, rough

    def duff(self):
        # Crumbly humus, mica grit, decomposing leaf plates and dropped needles.
        # Individual fragments have mass and curved cross sections. Stamp into
        # the same height field so they share normals, packing and occlusion.
        f = self.noise
        mat, clods, silt = f(8), f(39), f(125)
        crumbs = .54*f(248) + .33*f(441) + .21*self.grains()
        patch = sat(.45 + .58*mat + .37*clods + .19*silt)
        loam = colour([.037, .022, .013], [.131, .084, .044], patch)
        loam *= np.maximum(.37, 1 + .34*silt + .51*crumbs)[..., None]
        z = 2.66*mat + 2.1*clods + 1.18*silt + .84*crumbs
        rough = .847 + .072*silt + .061*crumbs
        r = self.rng
        for kind, count, lengths, aspect in (
                ("grit", 2800, (3, 13), (.39, .95)),
                ("chip", 195, (13, 51), (.38, .89)),
                ("flake", 290, (12, 63), (.22, .60)),
                ("needle", 740, (22, 75), (.035, .076))):
            for _ in range(count):
                x, y = r.integers(0, self.n, 2)
                if patch[y, x] + r.random() < (.63 if kind in ("needle", "flake") else .34):
                    continue
                a = r.uniform(*lengths)*.5
                b = max(.65*self.mm, a*r.uniform(*aspect))
                theta = r.uniform(-np.pi, np.pi)
                co, si = np.cos(theta), np.sin(theta)
                radius = int((a + .4*b)/self.mm + 2)
                edge = np.arange(-radius, radius+1)
                idx = np.ix_((edge+y) % self.n, (edge+x) % self.n)
                dx, dy = edge[None, :]*self.mm, edge[:, None]*self.mm
                t = (co*dx + si*dy)/a
                w = (co*dy - si*dx)/b
                tone = r.random()
                stone = kind in ("grit", "chip")
                if stone:
                    d = np.maximum((t*t + w*w)**.5, np.abs(.87*t + .78*w + .17))
                    d += .13*crumbs[idx] + .057*silt[idx]
                    tint = np.array([.93, .88, .80])*(.038 + .237*tone**1.75)
                    rise = min(7.5, .69*b) * sat(1-d*d)**.55
                    polish = .59 + .19*r.random()
                else:
                    w += r.uniform(-.22, .22)*a/b*t*t
                    d = np.abs(w) + t*t*(.82 if kind == "flake" else .37)
                    d = np.maximum(d, np.abs(t))
                    if kind == "flake":
                        d += .29*crumbs[idx]
                    tint = np.array([.94, .56 + .19*r.random(), .20])*(.052 + .26*tone)
                    rise = .61 + .57*sat(1-np.abs(3*w)) + .4*sat(w*w)
                    polish = .73 + .13*r.random()
                mask = 1 - smooth(.75, 1.09, d)
                # Partially bury stone rims. Keep fines in the interstices.
                if stone:
                    rise += .44*(z[y, x] - z[idx])
                    mask *= smooth(-.5, .32, rise)
                z[idx] += mask*rise
                loam[idx] = mix(loam[idx], tint*(1+.24*crumbs[idx])[..., None], mask[..., None])
                rough[idx] = mix(rough[idx], polish + .064*crumbs[idx], mask)
        return loam, z, rough

def pack(tile, albedo, mm, rough):
    """DX normal XY points down the height gradient in increasing UV. No baked lights."""
    du, dv = [(np.roll(mm, -1, k)-np.roll(mm, 1, k))/(2*tile.mm) for k in (1, 0)]
    inv = 1 / np.sqrt(1 + du*du + dv*dv)
    normal = np.stack((-du*inv, -dv*inv, inv), axis=-1)
    # Local horizon estimate from eight directions at 2.5, 7.5 and 22.5 mm.
    # Remove the tangent plane so even a steep planar facet stays unoccluded.
    occlusion = np.zeros_like(mm)
    for x, y in ((1, 0), (0, 1), (-1, 0), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1)):
        horizon = 0
        for r in (2, 6, 18):
            delta = (np.roll(mm, (-y*r, -x*r), (0, 1)) - mm)/(r*tile.mm)
            horizon = np.maximum(horizon, (delta - du*x - dv*y)*inv/(x*x+y*y)**.5)
        occlusion += horizon / np.sqrt(1 + horizon*horizon)
    ao = np.maximum(.47, 1 - .114*occlusion)
    # Normalized signed height -16..16 mm. Height ranks affect blending only.
    orh = np.stack((ao, np.clip(rough, .36, .97), .5 + mm/32), axis=-1)
    srgb = np.where(albedo <= .0031308, 12.92*albedo,
                    1.055*np.maximum(albedo, 0)**(1/2.4) - .055)
    result = {}
    for name, field in (("Base", srgb), ("Normal", normal*.5 + .5), ("ORH", orh)):
        if not np.isfinite(field).all():
            raise ValueError("Non-finite " + name)
        result[name] = np.rint(sat(field)*255).astype(np.uint8)
    return result


def tga(rgb):
    h, w, channels = rgb.shape
    if channels != 3 or rgb.dtype != np.uint8:
        raise ValueError("Expected byte RGB")
    return struct.pack("<BBB9xHHBB", 0, 0, 2, w, h, 24, 32) + rgb[..., ::-1].tobytes()


def bake(out):
    out.mkdir(parents=True, exist_ok=False)
    info = {"width_mm": WIDTH, "size_px": SIZE, "seeds": SEEDS,
            "source_sha256": hashlib.sha256(Path(__file__).read_bytes().replace(b"\r", b"")).hexdigest(),
            "numpy": np.__version__, "files": {}}
    for kind, seed in SEEDS.items():
        tile = Tile(seed)
        fields = tile.gneiss() if kind == "Gneiss" else tile.duff()
        for channel, data in pack(tile, *fields).items():
            name = f"T_{kind}_{channel}.tga"
            payload = tga(data)
            with (out / name).open("xb") as f:
                f.write(payload)
            info["files"][name] = dict(sha256=hashlib.sha256(payload).hexdigest(), bytes=len(payload))
    (out / "bake.json").write_text(json.dumps(info, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(info))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("edition", help="New relative output directory, e.g. F1")
    args = parser.parse_args()
    if not args.edition.isalnum():
        parser.error("Use an alphanumeric edition")
    bake(DEST / args.edition)

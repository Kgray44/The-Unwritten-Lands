"""Original river and storm-beach shingle. Native UV1 still owns the bank."""
from hashlib import sha256
import json
from pathlib import Path
import numpy as np

from Bake import DEST, SIZE, WIDTH, Tile, pack, sat, smooth, mix, colour, tga

SEED = 247901


def shingle(tile):
    rng, f = tile.rng, tile.noise
    bar, grit = f(5, 9), f(75, 143)
    fleck = .34*f(240) + .20*tile.grains()
    salt = .34*f(13) + .18*grit + .1*bar
    level = 1.1*bar + .71*grit + .63*fleck
    sand = colour([.078, .052, .031], [.266, .211, .148], sat(.54 + salt + fleck))
    roughness = .825 + .081*grit + .071*fleck
    # Random, partially buried ellipsoids cut by planes, with varying abrasion.
    # The exposed envelope prevents surfaces on top of one another adding height.
    top = level.copy()
    rock = sand.copy()
    finish = roughness.copy()
    for population, low, high in ((8100, 4, 16), (1400, 13, 37), (325, 34, 84)):
        for _ in range(population):
            x, y = rng.integers(0, tile.n, 2)
            if rng.random() > .76 + bar[y, x]*.40:
                continue
            a = rng.uniform(low, high)*.5
            b = a*rng.uniform(.42, .96)
            theta = rng.normal(.46, .88)
            co, si = np.cos(theta), np.sin(theta)
            radius = int(a*1.28/tile.mm) + 2
            edge = np.arange(-radius, radius+1)
            ix = np.ix_((edge+y) % tile.n, (edge+x) % tile.n)
            dx, dy = edge[None, :]*tile.mm, edge[:, None]*tile.mm
            u, v = (co*dx + si*dy)/a, (co*dy - si*dx)/b
            worn = rng.uniform(.12, .84)
            d = (u*u + v*v)**.5
            facets = np.maximum(np.abs(.86*u-.71*v+.11), np.abs(.50*u+.94*v-.13))
            d = mix(np.maximum(d, facets), d, worn) + .073*fleck[ix]
            # A tilted crown, abraded at the edges, with chips at the margin.
            crown = sat(1-d*d)
            height = min(11., b*.76)*rng.uniform(.55, 1.)*crown**.64
            h = level[y, x] - .34 + height*(1+.21*u-.14*v) + .23*fleck[ix]
            winner = (d < 1.) & (h > top[ix])
            if not winner.any():
                continue
            m = rng.random()
            if m < .45:  # slate
                tint = [.062, .064, .066]
            elif m < .71:  # quartzite
                tint = [.23, .219, .186]
            elif m < .86:  # weathered oxide
                tint = [.179, .091, .048]
            else:
                tint = [.123, .131, .112]
            tint = np.array(tint)*rng.uniform(.58, 1.56)
            band = u*rng.uniform(-1, 1) + v + rng.uniform(-.77, .77)
            fill = (1-smooth(.012, .14, np.abs(band+.08*fleck[ix])))*float(m < .138)
            grain = 1 + .29*fleck[ix] + .16*grit[ix]
            colour_here = mix(tint*grain[..., None], [.33, .288, .239], .72*fill[..., None])
            rock[ix] = np.where(winner[..., None], colour_here, rock[ix])
            finish[ix] = np.where(winner, .748-.218*worn+.05*fleck[ix]-.07*fill, finish[ix])
            top[ix] = np.where(winner, h, top[ix])
    cover = smooth(.02, .67, top-level)
    return mix(sand, rock, cover[..., None]), top, mix(roughness, finish, cover)


def bake():
    out = DEST / "F2"
    out.mkdir(parents=True, exist_ok=False)
    tile = Tile(SEED)
    info = {"width_mm": WIDTH, "size_px": SIZE, "seeds": {"Shingle": SEED},
            "source_sha256": sha256(Path(__file__).read_bytes().replace(b"\r", b"")).hexdigest(),
            "numpy": np.__version__, "files": {}}
    for channel, data in pack(tile, *shingle(tile)).items():
        name = f"T_Shingle_{channel}.tga"
        payload = tga(data)
        with (out/name).open("xb") as file:
            file.write(payload)
        info["files"][name] = dict(sha256=sha256(payload).hexdigest(), bytes=len(payload))
    (out/"bake.json").write_text(json.dumps(info, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(info))


if __name__ == "__main__":
    bake()

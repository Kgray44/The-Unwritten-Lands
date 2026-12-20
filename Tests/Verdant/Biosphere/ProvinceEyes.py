"""Geometry-only comparison for a sealed Province ForestSurvey run.

Run with Python -B, Arbor source and redirected V3_OPTICS log as arguments.
No view influences persistent growth. Counts use exact one-metre surface
breakpoints and at-rest masked level-one geometry. The zenith lens has
90 degrees square FOV and a 20 m vertical limit. No native GPU inference.
"""
import csv
from functools import lru_cache
from pathlib import Path
import sys
import NurseEyes as V

E, Z, np = V.E, V.Zenith, V.np
Heights = np.array([.55, .9, 1.25, 1.58, 1.9, 2.3, 3.])


def read(path):
    key = None
    with open(path, encoding="utf-8-sig") as f:
        for line in f:
            if not line.startswith("@"):
                continue
            label, *s = line.split()
            if label == "@province":
                assert key is None and len(s) == 14
                key, grid, eyes, rows = tuple(s), [], [], {}
            elif label == "@ground":
                assert int(s[0]) == len(grid)-64 and len(s) == 130
                grid.append([int(n)*.001 for n in s[1:]])
            elif label == "@eye":
                eyes.append(np.array(s, float))
            elif label == "@plant":
                assert len(s) == 20 and key is not None
                layer, ident, code, mount, slot = map(int, s[:5])
                assert layer in (0, 1, 2) and ident not in rows
                assert ident >> 32 == int(key[0])
                assert ident >> 24 & 255 == (81, 82, int(key[9]))[layer]
                matrix = np.array(s[8:], float).reshape(4, 3)
                matrix[0, :2] -= np.array(key[-2:], float)
                assert np.isfinite(matrix).all() and np.linalg.det(matrix[1:]) > 0.
                assert np.all(matrix[0, :2] >= -64.) and np.all(matrix[0, :2] < 64.)
                rows[ident] = (layer, code, mount, slot, float(s[5]), int(s[6]), float(s[7]), matrix)
            elif label == "@sealed":
                assert key and len(grid) == 129 and int(s[0]) == len(rows)
                assert [(e[0], e[1]) for e in eyes] == [
                    (x,y) for y in (32,-32) for x in (-24,-8,8,24)]
                yield key, np.array(grid), eyes, rows
                key = None
            else:
                raise ValueError(label)
    assert key is None, "partial survey"


def elevation(grid, x, y):
    i, j = np.floor(x).astype(int)+64, np.floor(y).astype(int)+64
    assert np.all((i >= 0) & (i < 128) & (j >= 0) & (j < 128))
    u, v = x % 1., y % 1.
    return (grid[j, i]*np.maximum(0., 1.-u-v)+grid[j, i+1]*np.minimum(u, 1.-v)+
            grid[j+1, i]*np.minimum(1.-u, v)+grid[j+1, i+1]*np.maximum(0., u+v-1.))


def terrain(grid, eye, axes, heights, climb):
    # Stations are integer vertices. Rays cross the shared triangles on
    # integer x, y and x+y. Solve the first affine segment reaching ground.
    assert np.all(eye[:2] == np.round(eye[:2]))
    shape = (1, len(axes))
    knots = [np.zeros(shape), np.full(shape, 20.)]
    for vel, n in zip((axes[:, 0], axes[:, 1], axes.sum(axis=1)), (20, 20, 40)):
        t = np.arange(1, n+1)[:, None]/np.maximum(abs(vel), 1.e-13)
        knots.append(np.minimum(20., t))
    t = np.sort(np.concatenate(knots), axis=0)
    x, y = eye[:2, None, None]+axes.T[:, None, :]*t
    dz = elevation(grid, x, y)-eye[2]-climb*t
    lo, hi = dz[:-1], dz[1:]
    out = []
    for h in heights:
        crossed = (lo < h) & (hi >= h)
        u = (h-lo)/np.where(crossed, hi-lo, 1.)
        out.append(np.where(crossed, t[:-1]+u*np.diff(t, axis=0), np.inf).min(axis=0))
    return np.array(out)


class Sky(Z.Zenith):
    def __init__(self, floor):
        self.optical = 1.58
        self.terrain = floor
        self.depth = np.full(len(Z.Ray), np.inf)


@lru_cache(maxsize=40)
def geometry(layer, code, mount, slot, spread):
    if layer == 2 or code == 206:
        tri, uv = V.opaque(code, spread)
        return tri, uv, 0
    if code == 101:
        assert mount in (1, 3)
        key = ("Escarpment" if mount == 3 else "Canopy", ("Pennon", "Drape", "Saddle")[slot])
    else:
        key = E.model_key(dict(Form=code, Id=0, Slope=int(mount == 2)), True)
        assert code not in (202,203,302) or mount == 2
    tri, uv, _, _ = E.geometry(*key)
    return tri, uv, code//100


class Layer:
    def __init__(self, ground):
        self.depth = np.full((len(Heights), E.Angles), np.inf)
        self.sky = Sky(ground)
        self.bands = np.zeros((5, E.N*E.N), dtype=bool)
        self.tris, self.meshes = 0, 0

    def add(self, row, eye, alpha, base, spread, mesh=None):
        layer, code, mount, slot, radius, _, _, frame = row
        origin = frame[0]-eye
        if max(abs(origin[:2])) > radius+20.:
            return
        tri, uv, family = geometry(layer, code, mount, slot, spread) if mesh is None else mesh
        self.meshes += 1
        self.tris += len(tri)
        points = tri@frame[1:]+origin
        if max(abs(origin[:2])) <= radius+8.:
            V.project(points, uv, family, alpha, self.bands, base)
        self.sky.add(points, uv, family, alpha)
        if np.hypot(*origin[:2]) <= 20.+radius:
            bottom = points[:, :, 2].min(axis=1)
            top = points[:, :, 2].max(axis=1)
            for i, height in enumerate(Heights):
                near = (bottom <= height) & (top > height)
                if near.any():
                    E.section(points[near], uv[near], family, alpha, height, self.depth[i])

    def merge(self, layers):
        for entry in layers:
            self.tris += entry.tris
            self.meshes += entry.meshes
            self.bands |= entry.bands
            np.minimum(self.depth, entry.depth, out=self.depth)
            np.minimum(self.sky.depth, entry.sky.depth, out=self.sky.depth)
        return self

def path_margin(rows, eye):
    # Conservative horizontal sweep of a .44 m radius 8 m +X segment.
    # Ignore Z, never infer usable terrain or access from a positive result.
    margin = np.inf
    for _, _, _, _, _, body, scale, frame in rows.values():
        if body:
            centre = frame[0]+.04*frame[1]-.02*frame[2]
            x, y = (centre-eye)[:2]
            margin = min(margin, np.hypot(x-np.clip(x, 0., 8.), y)-.16*scale-.44-.024)
    return margin


def station(grid, rows, sample, alpha):
    eye = sample[:3]
    assert abs(elevation(grid, eye[0], eye[1])-eye[2]) < 1.e-6
    sky = terrain(grid, eye, Z.Ray[:, :2], [1.58], 1.)[0]
    ground = terrain(grid, eye, E.Axes, Heights, 0.)
    xy = (np.arange(E.N)-(E.N-1)*.5)*E.Pitch
    x, y = np.meshgrid(xy+eye[0], xy+eye[1])
    base = elevation(grid, x.ravel(), y.ravel())-eye[2]
    adult, shrubs, herbs, old, new = [Layer(sky) for _ in range(5)]
    for row in rows.values():
        if row[1] == 206:
            old.add(row, eye, alpha, base, False)
            new.add(row, eye, alpha, base, True)
        else:
            (adult, shrubs, herbs)[row[0]].add(row, eye, alpha, base, False)
    assert old.tris == new.tris
    base_hit = (adult.depth < ground) & (adult.depth <= 20.)
    for name, stacks in (("adult", [adult]), ("woody", [adult, shrubs, old]),
                         ("complete", [adult, shrubs, old, herbs]),
                         ("underleaf", [adult, shrubs, new, herbs])):
        total = Layer(sky).merge(stacks)
        depth = total.depth
        hit = (depth < ground) & (depth <= 20.)
        earth = (ground <= 20.) & ~hit
        added = hit & ~base_hit & (depth >= 5.)
        assert not (base_hit & ~hit).any()
        pressure = added.sum(axis=1)/E.Angles
        diff = total.tris-adult.tris
        for j,h in enumerate(Heights):
            efficiency = 100000.*pressure[j]/diff if diff else ""
            gap = ~hit[j] & ~earth[j]
            # Longest connected open arc, including the seam at zero degrees.
            closed = np.flatnonzero(~gap)
            arc = E.Angles if not len(closed) else np.diff(np.r_[closed,closed[0]+E.Angles]).max()-1
            yield [name, h, *total.bands.mean(axis=1), *total.sky.report(),
                   earth[j].mean(), gap.mean(), arc, hit[j].mean(),
                   (hit[j] & (depth[j] >= 5.)).mean(), pressure[j],
                   np.median(np.where(gap, 21., np.minimum(depth[j], ground[j]))),
                   total.meshes, total.tris, diff, efficiency]


def verify():
    Z.validate()
    # Analytic ground at z = 0.4 x. Horizontal rays hit at 2 and
    # 4 metres. No hit climbing faster, none facing downhill.
    grid = np.tile(np.arange(-64, 65)*.4, (129, 1))
    axes = np.array([[1.,0.], [-1.,0.]])
    d = terrain(grid, np.zeros(3), axes, [.8,1.6], 0.)
    assert np.allclose(d[:,0], [2.,4.]) and np.isinf(d[:,1]).all()
    assert np.isinf(terrain(grid, np.zeros(3), axes, [.8], 1.)).all()
    # An anti-diagonal ridge whose height is zero along x=y at the
    # endpoints but one at the centre. Catch the interior crossing.
    grid.fill(0.)
    grid[64,65] = grid[65,64] = 1.
    d = terrain(grid, np.zeros(3), np.array([[1.,1.]]), [.9], 0.)
    assert abs(d[0,0]-.45) < 1.e-10


def main(arbor, path):
    sys.path[:0] = [str(Path(arbor)/leaf) for leaf in
                    ("Tools/Verdant/Arbor","Tools","Tests/Verdant/Arbor")]
    sys.path.insert(0, str(Path(__file__).resolve().parents[3]/"Tools/Verdant/Biosphere"))
    import Branchlets
    alpha = np.frombuffer(Branchlets.build(),np.uint8).reshape(1024,1024,4)[:,:,3].astype(float)/255.
    verify()
    out = csv.writer(sys.stdout)
    out.writerow(("Seed Layout Terrain Water Occupancy Ecology Events Lower Colonies Tag Mode District "
                  "RegionX RegionY Set X Y Z Grade Coast Bank TrunkMargin GroundLost GroundAdded "
                  "Arm Eye Low Young Mid High Top Sky ZenithPlants ZenithGround "
                  "Earth Open ArcDeg Plant Hit5to20 Added5to20 Median21 Meshes TrisL1 ExtraL1 "
                  "GainPer100k").split())
    controls = {}
    for key, grid, eyes, rows in read(path):
        adults = {i: (*r[:-1], r[-1].tobytes()) for i,r in rows.items() if r[0] == 0}
        herbs = {i for i,r in rows.items() if r[0] == 2}
        sample = key[:7]+key[11:]
        mode = int(key[10])
        if mode == 0:
            assert sample not in controls
            controls[sample] = (adults, herbs, grid, set())
        parents, prior, ground, seen = controls[sample]
        assert mode not in seen and parents == adults and np.array_equal(ground,grid)
        seen.add(mode)
        for eye in eyes:
            x,y = eye[:2]+np.array(key[-2:],float)
            prefix = [*key,"holdout" if eye[1]<0 else "primary", x, y, *eye[2:],
                      path_margin(rows,eye[:3]), len(prior-herbs), len(herbs-prior)]
            for values in station(grid, rows, eye, alpha):
                out.writerow(prefix+values)
    assert controls and all(modes == {0,1,2} for *_,modes in controls.values())


if __name__ == "__main__":
    main(*sys.argv[1:])

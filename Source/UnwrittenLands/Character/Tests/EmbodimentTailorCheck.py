"""Offline topology, UV, fit and material checks for both original garment LODs."""
from math import dist, isfinite
from EmbodimentTailor import Cloth, boots, tunic, delta, cross, THREAD


def check(make, lod):
    g = Cloth(lod)
    make(g)
    size = len(g.p)
    assert size == len(g.n) == len(g.data) == len(g.uv)
    assert all(isfinite(x) for buf in (g.p, g.n, g.data, g.uv) for v in buf for x in v)
    assert all(abs(dist(v, (0, 0, 0))-1.) < 1e-6 for v in g.n)
    assert len(g.f) == len(set(g.f))
    assert all(0 <= k <= THREAD and 0.3 < dye < 1.6 for k, dye in g.data)
    assert set(range(size)) == {i for f in g.f for i in f}
    for i, j, k in g.f:
        # Clockwise winding and a nondegenerate tangent basis throughout.
        a = delta(g.p[k], g.p[i])
        b = delta(g.p[j], g.p[i])
        face = cross(a, b)
        average = tuple(sum(c) for c in zip(g.n[i], g.n[j], g.n[k]))
        assert sum(x*y for x, y in zip(face, average)) > 1.e-7
        assert g.data[i][0] == g.data[j][0] == g.data[k][0]
        u, v = delta(g.uv[k], g.uv[i])
        s, t = delta(g.uv[j], g.uv[i])
        assert abs(u*t-s*v) > 1.e-10
    return g


if __name__ == "__main__":
    for level in (0, 1):
        top, shoes = check(tunic, level), check(boots, level)
        budget = 56000 if not level else 15000
        assert len(top.f)+len(shoes.f) < budget
        assert 4. < min(max(p[2] for p in shoes.p)-min(p[2] for p in top.p), 10.)
        assert -.2 <= min(p[2] for p in shoes.p) <= .1
        assert 152. < max(p[2] for p in top.p) < 154.
        assert all(abs(x) > 5. for x, _, _ in shoes.p)
        for sign in (-1, 1):
            # The forearm projects forward. The cuff must follow that tilt.
            cuff = [p for p in top.p if p[0]*sign > 41 and p[2] < 109.]
            assert len(cuff) > 20
            assert min(p[1] for p in cuff) < 12. < max(p[1] for p in cuff)
        print("TAILOR_GEOMETRY PASS", level, "tunic", len(top.f), "boots", len(shoes.f))

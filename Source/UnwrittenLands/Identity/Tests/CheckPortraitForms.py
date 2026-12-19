"""Offline LOD0 deformation, eye, geometry and jaw checks on actual Wren vertices."""
from pathlib import Path
import sys
import numpy as np
import IdentityPortrait as portrait


def area(p, triangles):
    a, b, c = p[triangles].transpose(1, 0, 2)
    return np.cross(b-a, c-a)


def validate(path, solver):
    base = portrait.source(path)
    from EmbodimentJaw import correct, displace, gaps, skin_sides
    from EmbodimentLocks import sample, standalone
    cases = standalone(Path(solver))
    reference = np.asarray(base["vertices"])
    triangles = np.asarray(base["faces"])
    masks = np.asarray(base["colors"])
    r, g, b, w = masks.T
    skin = triangles[np.all((r+g+b)[triangles] == 0., axis=1)]
    a0 = area(reference, triangles)
    for shape in portrait.SCULPTS:
        for style in portrait.STYLES:
            data = portrait.sculpt(base, shape, style)
            p, n = np.asarray(data["vertices"]), np.asarray(data["normals"])
            assert np.isfinite(p).all() and np.isfinite(n).all()
            assert all(data[k]==base[k] for k in ("faces","uv","colors"))
            # Preserve the moving eyes, lashes, brows, neck seam and lid skin.
            fixed = (g==1)|((r==0)&((p[:,2]>=2.48)|(p[:,2]<=-8.3)|(b==1)))
            assert np.array_equal(reference[fixed], p[fixed])
            for side in [-1,1]:
                eyes = p[(g==1)&(p[:,1]*side>0)]
                assert len(eyes)==276
                centre = (eyes.max(axis=0)+eyes.min(axis=0))*.5
                assert np.max(abs(centre-[7.84,3.046*side,4.119])) < .25, centre
            a1 = area(p,triangles)
            ratio = (a1*a0).sum(axis=1)/(a0*a0).sum(axis=1)
            assert np.min(ratio)>.3 and np.max(ratio)<1.5, (ratio.min(),ratio.max())
            assert abs(p[:,2]-3.).max()<22. and abs(p[:,1]).max()*1.075<16.
            # Match Embodiment's near-jaw probe on re-shaped moving ends.
            table = skin_sides(p[skin])
            ends = (r==1)&(b==1)&(w>.08)&(p[:,2]<4.)&(abs(p[:,1])>4.5)
            ix = np.full(len(p), -1, dtype=int)
            ix[ends] = np.arange(ends.sum())
            cards = ix[triangles[np.all(ends[triangles],axis=1)]]
            q, weight = p[ends], w[ends]
            worst = np.full(2,np.inf)
            for case, field in cases:
                wet = .76 if case==1 or case>=110 else 0.
                flow = sample(q,np.ones_like(weight),weight,field)
                for tip in ([.0] if style=="Tuck" else [-1.,.45,2.]):
                    rest = displace(q,weight,np.zeros((3,3)),wet,tip)
                    shifted = correct(q,weight,rest+flow)
                    centres = np.mean(shifted[cards],axis=1)
                    worst = np.minimum(worst,[gaps(table,shifted).min(),gaps(table,centres).min()])
            print(shape,style,"jaw mm",np.round(worst*10,3),"area",round(ratio.min(),3),
                  "max delta mm",np.round(abs(p-reference).max(axis=0)*10,2),flush=True)
            assert worst.min()>0, worst


if __name__=="__main__":
    validate(*sys.argv[1:])

"""Verify the actual submitted source meshes and their checked rest envelopes."""
from math import hypot, isfinite
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"/"Landscape"))
import BeachArt as art
from Flora import add, cross, mul

def audit():
    results = set()
    for name in art.NAMES:
        xlim,ylim = (84,39) if name in art.WOOD else (41,41)
        sizes = []
        for lod in (0,1):
            m = art.model(name,lod)
            sizes.append(len(m.faces))
            assert m.points==art.model(name,lod).points
            assert all(abs(x)<xlim and abs(y)<ylim and -15<z<17 and
                       hypot(x,y)<(93 if name in art.WOOD else 50) for x,y,z in m.points)
            assert all(isfinite(t) for p in m.normals for t in p)
            assert all(c[3]==0. for c in m.colors)
            assert min(p[2] for p in m.points)<-1
            for face in m.faces:
                p,q,r = [m.points[i] for i in face]
                n = cross(add(q,mul(p,-1)),add(r,mul(p,-1)))
                assert hypot(*n)>1.e-5, (name,lod,face)
            results.add(tuple(m.points))
        assert 0<sizes[1]<sizes[0]<2000
        print(name,sizes)
    assert len(results)==12

if __name__=="__main__":
    audit()

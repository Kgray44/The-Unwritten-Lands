"""Offline geometry checks for the two native pack LODs."""
from EmbodimentPack import geometry
from math import dist, isfinite
for lod in [0,1]:
    points, colors, faces, normals, uv = geometry(lod)
    assert all(all(map(isfinite,v)) for arr in (points,colors,normals,uv) for v in arr)
    assert len(points)==len(colors)==len(normals)==len(uv)
    assert all(abs(dist(n,(0,0,0))-1.)<1.e-6 for n in normals)
    assert max(c[-1] for c in colors)==1.
    assert all(0<=v<=1 for c in colors for v in c)
    assert len(set(faces))==len(faces)
    assert len(faces)<(14000 if not lod else 2500)
    areas=[]
    for face in faces:
        a,b,c = (points[i] for i in face)
        x,y,z=dist(a,b),dist(a,c),dist(b,c)
        s=(x+y+z)*.5
        areas.append(s*(s-x)*(s-y)*(s-z))
    assert min(areas)>1.e-10
    print("PACK_GEOMETRY PASS",lod,len(points),len(faces),min(areas))

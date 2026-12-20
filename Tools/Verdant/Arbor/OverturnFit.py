"""V08, opt-in A33 revision 3302. Never overwrite Overturn or its derivatives.
All coordinates in the original local cm. No body, registration or import.
"""
from hashlib import sha256
from random import Random
from struct import Struct
import Blowdown as control

REVISION=3302
FORM=451
NAME="SM_Blowdown_OverturnFit"
MATERIAL="MI_RedSpruceC_Gale"
FIT_LOD0="11da646ebd5ae665f56d8f90c66b3a72646316a487394a7ee7b4e8a653e67708"
# All channels and clockwise faces in original order. Changes to the
# generator require requalification, even if the face count still matches.
CONTROL=(
    "0de346c1e02a5356f8ec0b6a90dfb9926b91799a810db1ebb4a8d53420ef31ee",
    "debbfd04691d5b1327ffdf8c2ce97a11298212d1a8815463a940a909afdc1286",
    "c317ac134377db7c9ab950778000337cc5b53b5bbea6fcd7a86637a382c18f6a",
    "ba5894e4383e66dc517cb0ffcafd2b9e34a825cf158969905511de335694eedb",
)
# Zero-based plate root, first vertex AFTER its k=3 heel, retained percent.
TIPS=((2,6929,78),(3,7119,85),(4,7309,96),(7,7879,98),
      (8,8069,95),(9,8259,87),(10,8449,88),(11,8639,80))


def signature(m):
    h=sha256()
    vertex,face=Struct("<12f"),Struct("<3I")
    for p,n,uv,c in zip(m.points,m.normals,m.uv,m.colors,strict=True):
        h.update(vertex.pack(*p,*n,*uv,*c))
    for f in m.faces:
        h.update(face.pack(*f))
    return h.hexdigest()


def displacement(j):
    # The original per-root stream uses one draw for reach, five for
    # the path and three per lateral. Read only the last lateral vector.
    rng=Random(839+j)
    for _ in range(1+5+3*3):
        rng.random()
    return rng.uniform(-14.,-5.),rng.uniform(-10.,6.),rng.uniform(9.,23.)


def model(name,lod):
    if name!="Overturn" or type(lod) is not int or lod not in range(4):
        raise ValueError("The V08 fitted plate is specific to 451, tiers 0 through 3")
    m=control.model(name,lod)
    if signature(m)!=CONTROL[lod]:
        raise ValueError("A33 source changed")
    if not lod:
        for j,start,pct in TIPS:
            v=displacement(j)
            # A uniform contraction of the centreline preserves the
            # direction frames. Translate whole rings to retain the bark
            # relief, torn grain offsets, radii and cap seam exactly.
            for a,b,axis in ((0,7,v),(7,21,control.add(v,(-7.,1.,3.)))):
                delta=control.mul(axis,.01*pct-1.)
                for index in range(start+a,start+b):
                    m.points[index]=control.add(m.points[index],delta)
        if signature(m)!=FIT_LOD0:
            raise ValueError("Unrecognized 451 terminal geometry")
    return m

"""Original alternatives for one accepted dry Scarp transform.

Centimetres, X along the contour and Y uphill. Each polygon is one closed
shard. Preserve the same support rings at both LODs. The existing SM_Spall
is the third shape and keeps its reviewed source, geometry and package.
"""
if __package__:
    from . import Spall
else:
    import Spall

# A long, broken ledge and a detached lip that runs out to a point.
SLIP = (
    ((-12,24),7.5,(
        (-112,14,5.0,.89),(-93,-3,5.3,.93),(-52,-9,7.4,.99),(-41,-5,8.2,1.06),
        (-19,-14,7.8,1.02),(27,-4,7.4,.96),(56,-8,6.7,.95),(101,6,4.8,.87),
        (89,19,5.7,.95),(110,35,5.0,.90),(66,47,6.1,1.01),(36,45,6.4,.96),
        (24,58,7.3,1.05),(-32,68,7.1,1.02),(-59,62,5.6,.94),(-71,48,5.7,.95),
        (-103,42,5.1,.92))),
    ((28,-44),6.4,(
        (-60,-37,4.6,.95),(-24,-55,5.2,.99),(-13,-66,5.5,1.01),(41,-72,6.3,1.02),
        (64,-62,5.9,.99),(95,-60,5.8,.96),(107,-39,4.7,.91),(62,-24,5.3,.95),
        (22,-28,5.7,.98),(6,-23,6.4,1.03),(-17,-29,5.5,.96)))
)

# A transverse split leaves a high wedge and three shorter fragments.
FANS = (
    ((-68,8),7.9,(
        (-110,2,5.4,.93),(-92,-41,6.9,1.02),(-69,-63,5.3,.91),(-48,-36,7.1,1.01),
        (-42,-15,7.8,1.06),(-24,9,8.3,1.04),(-30,38,7.6,.98),(-20,65,6.4,.95),
        (-60,77,6.1,.97),(-80,59,5.2,.96),(-86,42,4.7,.91),(-109,28,5.8,.99))),
    ((17,36),7.3,(
        (-10,24,6.6,.95),(-14,5,7.4,1.04),(4,-2,7.1,1.01),(41,12,5.1,.95),
        (37,29,6.0,.96),(51,51,6.4,1.03),(36,64,6.2,1.01),(2,76,5.2,.91),
        (-7,53,5.8,.92))),
    ((77,0),6.5,(
        (57,-3,5.2,.95),(52,-24,5.8,1.01),(66,-41,5.1,.97),(95,-15,6.0,1.01),
        (91,4,6.2,.98),(109,15,4.7,.94),(67,42,5.4,1.01),(53,20,5.1,.94))),
    ((1,-43),6.7,(
        (-28,-44,5.1,.96),(-39,-67,5.5,.92),(-10,-76,6.7,1.03),(13,-60,6.3,.95),
        (33,-58,5.9,.97),(39,-34,5.3,.99),(12,-17,6.0,1.02),(-18,-22,5.6,.95)))
)
SHAPES = {Spall.NAME:Spall.CHIPS, "SM_SlipBed":SLIP, "SM_Splinters":FANS}


def model(flora,name,level):
    if name==Spall.NAME:
        return Spall.model(flora,level)
    if level not in (0,1):
        raise ValueError("Two authored levels")
    mesh = flora.Mesh()
    for center,peak,outline in SHAPES[name]:
        Spall._chip(flora,mesh,center,peak,outline,level)
    return mesh

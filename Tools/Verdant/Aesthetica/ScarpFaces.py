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
    ((-27,19),7.5,(
        (-109,-8,5.0,.89),(-79,-14,5.3,.93),(-49,-10,7.4,.99),(-41,-5,8.2,1.06),
        (-19,-14,7.8,1.02),(27,-4,7.4,.96),(56,-8,6.7,.95),(101,6,4.8,.87),
        (89,19,5.7,.95),(110,35,5.0,.90),(66,47,6.1,1.01),(36,45,6.4,.96),
        (24,63,7.3,1.05),(-9,61,7.1,1.02),(-34,44,5.6,.94),(-38,29,5.7,.95),
        (-69,20,5.1,.92))),
    ((28,-44),6.4,(
        (-60,-37,4.6,.95),(-24,-55,5.2,.99),(-13,-66,5.5,1.01),(41,-72,6.3,1.02),
        (64,-62,5.9,.99),(95,-60,5.8,.96),(107,-39,4.7,.91),(62,-24,5.3,.95),
        (22,-28,5.7,.98),(6,-23,6.4,1.03),(-17,-29,5.5,.96)))
)

# Three splinters along an oblique break, clear of the taper above.
FANS = (
    ((-62,-37),7.4,(
        (-107,-69,4.8,.91),(-88,-74,5.7,.96),(-62,-70,6.2,.99),(-41,-62,6.9,1.02),
        (-25,-56,7.4,1.04),(-29,-28,7.7,1.06),(-19,-10,7.1,1.01),(-32,17,5.4,.95),
        (-54,-5,5.0,.91),(-78,-15,5.4,.98),(-86,-38,5.2,.94),(-103,-47,4.7,.90))),
    ((6,6),6.5,(
        (-10,-27,6.7,1.02),(-1,-41,6.4,.97),(16,-24,6.3,.96),(14,2,5.8,.91),
        (26,19,5.1,.94),(20,38,5.5,.98),(11,46,5.8,.94),(-5,35,6.8,1.05),
        (-10,16,6.4,.99),(-6,-7,7.1,1.02))),
    ((66,42),7.8,(
        (37,-15,6.5,.97),(62,4,6.8,.99),(73,21,6.3,.94),(82,18,5.9,.97),
        (106,36,5.2,.91),(85,49,5.6,.95),(98,71,5.0,.93),(77,74,6.1,.99),
        (57,68,7.8,1.05),(43,49,8.3,1.09),(34,32,7.4,1.02),(41,20,7.8,1.04)))
)
SHAPES = {Spall.NAME:Spall.CHIPS, "SM_SlipBed":SLIP, "SM_Splinters":FANS}
FOLDER = "/Game/UnwrittenLands/Verdant/Aesthetica/Scarps"
ADDITIONS = tuple(name for name in SHAPES if name!=Spall.NAME)


def model(flora,name,level):
    if name==Spall.NAME:
        return Spall.model(flora,level)
    if level not in (0,1):
        raise ValueError("Two authored levels")
    mesh = flora.Mesh()
    for center,peak,outline in SHAPES[name]:
        Spall._chip(flora,mesh,center,peak,outline,level)
    return mesh

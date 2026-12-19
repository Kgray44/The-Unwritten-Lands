"""Original low, broken exposure for the four reviewed Cove scarps.

Scarp coordinates in cm. X follows the contour, Y climbs the slope.
Each outline runs counterclockwise around an independent seated fragment.
The last two numbers are the chipped shoulder height and mineral value.
"""
from math import hypot

SIZES = (1., .13)
ROCK = "/Game/UnwrittenLands/Landscape/M_LittoralBeds"
FOLDER = "/Game/UnwrittenLands/Verdant/Aesthetica/Cove"
NAME = "SM_Spall"

# A single dipping bed parts at the joint, with a smaller exposed toe.
# The outer points of each chip are invariant across both authored LODs.
CHIPS = (
    ((-49,32), 8.1, (
        (-110,20,5.1,.94), (-96,4,6.7,.90), (-63,0,8.4,.98), (-49,2,8.6,1.08),
        (-37,-5,7.1,1.04), (-12,-7,6.0,.93), (0,21,7.5,1.), (-5,31,6.0,.86),
        (3,45,5.3,.94), (-22,60,6.6,1.07), (-72,72,6.2,1.04),
        (-92,63,5.8,1.02), (-112,42,5.6,1.))),
    ((52,7), 6.9, (
        (7,18,5.5,.89), (2,-5,6.0,.88), (19,-16,7.4,1.), (24,-28,7.7,.96),
        (68,-33,7.2,1.04), (99,-24,5.0,.92), (108,-8,5.5,.98),
        (95,2,5.7,.89), (101,12,6.8,1.04), (79,31,6.3,1.09),
        (32,44,5.1,.99), (12,43,5.4,.95))),
    ((-25,-39), 6.5, (
        (-80,-36,4.9,1.), (-69,-50,5.5,.97), (-74,-59,5.2,1.04),
        (-22,-76,5.7,.97), (9,-66,6.0,1.), (25,-49,5.2,.92),
        (11,-29,5.3,.89), (-2,-18,6.6,.90), (-48,-12,6.2,.94), (-60,-22,5.9,1.)))
)


def _chip(flora, mesh, center, peak, outline, level):
    cx, cy = center
    start = len(mesh.points)
    first = len(mesh.faces)

    def vertex(x, y, z, value):
        # LittoralBeds takes linear rock pigment. No bend or opacity mask.
        rgb = (.119*value, .114*value, .105*value)
        return mesh.v((x,y,z), flora.UP, rgb, 0., x*.01, y*.01)

    base = vertex(cx,cy,-15.,.88)
    previous = None
    # The bottom and the entire ground crossing keep the support normal.
    # A chipped arris breaks the exposed rim in the near mesh only.
    rings = (1.,.79,.64,.49,.29) if level == 0 else (1.,.79,.64,.29)
    for radius in rings:
        row = []
        for x,y,lip,pigment in outline:
            if radius == 1.:
                z, value = -11., 1.
            elif radius == .79:
                z, value = 3.8, 1.
            elif radius == .64:
                z, value = lip, pigment
            elif radius == .49:
                z = .57*lip+.43*peak+(.48 if pigment >= 1. else -.36)
                value = pigment*(1.06 if pigment >= 1. else .98)
            else:
                z, value = .34*lip+.66*peak, .45*pigment+.56
            row.append(vertex(cx+(x-cx)*radius, cy+(y-cy)*radius, z, value))
        loop = row+row[:1]
        if previous:
            mesh.join(previous, loop)
        else:
            mesh.faces.extend((base,a,b) for a,b in zip(loop,loop[1:]))
        previous = loop
    pole = vertex(cx,cy,peak,1.01)
    mesh.faces.extend((a,pole,b) for a,b in zip(previous,previous[1:]))

    # Mesh winding follows Landscape. Share weighted normals across adjacent
    # facets on the exposed crown, never with the buried back or bevel.
    mesh.normals[base] = (0.,0.,-1.)
    crown = start+1+2*len(outline)
    normals = {i: flora.ZERO for i in range(crown,pole+1)}
    for tri in mesh.faces[first:]:
        a,b,c = (mesh.points[i] for i in tri)
        n = flora.cross(flora.add(c,flora.mul(a,-1.)),flora.add(b,flora.mul(a,-1.)))
        for i in tri:
            if i in normals:
                normals[i] = flora.add(normals[i],n)
    for i,n in normals.items():
        if not n[2] > 0. or hypot(*n) < .01:
            raise ValueError("Invalid exposed facet")
        mesh.normals[i] = flora.unit(n)


def model(flora, level):
    if level not in (0,1):
        raise ValueError("Two authored levels")
    mesh = flora.Mesh()
    for center,peak,outline in CHIPS:
        _chip(flora,mesh,center,peak,outline,level)
    return mesh

"""Offline rock study for RockShelter.h. Original geometry in centimetres.

The local X axis faces the approach. The uncut terrain forms the back wall.
This model has no placement, collision, palette entry or live game activation.
"""
from math import cos, sin, tau
from random import Random
from Flora import Mesh, mul, unit


def formation(backing=550):
    if backing not in (450,550):
        raise ValueError("backing")
    rng=Random(31811)
    m=Mesh()

    def flake(x,y,outline,lo,hi,tone,roof=False):
        # Soft bands of dark shale retreat from the edge of the caprock.
        # Keep angular fractures continuous from soffit to upper bevel.
        prev=None
        for z,scale,nz in ((lo,.955,-.92),(lo+.23*(hi-lo),1.,-.14),
                           (lo+.76*(hi-lo),.973,.16),(hi,.9,.9)):
            row=[]
            for j,(u,v) in enumerate(outline):
                # Keep the rear edge in the surveyed cliff, even on the bevel.
                a=x+u*scale
                b=y+v*scale
                if roof and x+u==-backing:
                    a=-backing
                waviness=2.7*sin(.042*a+.014*b)+1.1*cos(.12*b)
                rise=b*(.021 if roof else .04)+waviness
                color=mul(tone,(.80+.13*nz+.09*sin(j*8.))*(.9 if z==lo else 1.))
                normal=unit((u/(330 if roof else 80),v/(275 if roof else 50),nz))
                row.append(m.v((a,b,z+rise),normal,color,0,j/len(outline),z*.01))
            pairs=list(zip(row,row[1:]+row[:1]))
            if prev is None:
                base=m.v((x,y,lo), (0,0,-1),mul(tone,.61),0,.5,0.)
                m.faces.extend((base,a,b) for a,b in pairs)
            else:
                m.join(prev+[prev[0]],row+[row[0]])
            prev=row
        top=m.v((x,y,hi),(0,0,1),tone,0,.5,1.)
        m.faces.extend((a,top,b) for a,b in pairs)

    # Two dipping courses across a single opening. The lower lip projects
    # farther seaward. Both beds bear against the cliff along their full back.
    for k,(lo,hi) in enumerate(((320,359),(342,380))):
        x=-backing*.43
        edge=[(-backing,-260),(-217,-276),(-62,-272),(61,-274),(126,-236)]
        for j in range(8):
            edge.append((rng.uniform(133,179)-23*k,-181+51*j))
        edge.extend([(115,224),(34,274),(-122,276),(-backing,260)])
        flake(x,0.,[(a-x,b) for a,b in edge],lo,hi,(.155,.151,.14) if k else (.12,.124,.14),True)

    start=len(m.faces)
    for sign in (-1,1):
        cuts=(-137,-22,42,110,158,222,253,297,368)
        for i,(lo,hi) in enumerate(zip(cuts,cuts[1:])):
            shape=[]
            phase=rng.uniform(-.24,.24)
            for j in range(10):
                a=phase+tau*j/10
                shape.append((cos(a)*rng.uniform(56,72),sin(a)*rng.uniform(33,45)))
            flake(rng.uniform(-7,7),230*sign,shape,lo-10,hi+10,
                  mul((.137,.142,.149),rng.uniform(.67,1.13)))
    return m,start

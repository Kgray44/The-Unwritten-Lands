"""Horizontal sections of source trunks at the contact and grove recording heights.

No Unreal scene queries. A local line and trunk transformed by the same
nonsingular instance matrix have the same intersection parameters.
"""
from math import cos, sin, tau
from pathlib import Path
import sys
from types import ModuleType
import unittest
from unittest.mock import patch

TOOLS=Path(__file__).resolve().parents[2]/"Tools"
sys.path[:0]=[str(TOOLS),str(TOOLS/"Landscape")]
import Flora


def trunks():
    # The original author uses an editor import for asset creation. Invoke
    # only its plain geometry with an empty module in the offline test.
    with patch.dict(sys.modules,{"unreal":ModuleType("unreal")}):
        import Fir
        import GroveArt
        for lod in range(3):
            stem=GroveArt._Mesh()
            Fir._trunk(stem,lod)
            yield "Fir",lod,stem
    for name in Flora.TREES:
        for lod in range(len(Flora.lod_sizes(name))):
            yield name,lod,Flora.model(name,lod)


def section(mesh,z):
    lines=[]
    for face in mesh.faces:
        ends=[]
        for i,j in zip(face,(face[1],face[2],face[0])):
            x,y,a=mesh.points[i]
            u,v,b=mesh.points[j]
            if (a<z)==(b<z):
                continue
            if mesh.colors[i][3] or mesh.colors[j][3]:
                raise ValueError("wind moves the contact section")
            t=(z-a)/(b-a)
            ends.append((x+t*(u-x)-4.,y+t*(v-y)+2.))
        if ends:
            p,q=ends
            lines.append((p,q))
    return lines


def distances(lines,yaw):
    c,s=cos(yaw),sin(yaw)
    hits=[]
    for (x,y),(u,v) in lines:
        a=y*c-x*s
        b=v*c-u*s
        if (a<0.)==(b<0.):
            continue
        t=-a/(b-a)
        hits.append((x+t*(u-x))*c+(y+t*(v-y))*s)
    return sorted(hits)


class TrunkSections(unittest.TestCase):
    def test_contact_and_record(self):
        for name,lod,mesh in trunks():
            for height in (100.,145.):
                lines=section(mesh,height)
                for j in range(36):
                    hits=distances(lines,tau*j/72)
                    self.assertEqual(len(hits),2,(name,lod,height,j))
                    # Endpoints of the original probe are +/-32 cm.
                    # Both faces must straddle its axis within 7 cm of
                    # the original 16 cm radius query capsule.
                    for d in (-hits[0],hits[1]):
                        self.assertLess(abs(d-16.),7.,(name,lod,height,j,d))


if __name__=="__main__":
    unittest.main()

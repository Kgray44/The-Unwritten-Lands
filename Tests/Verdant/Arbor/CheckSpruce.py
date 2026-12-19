"""Offline A1 recipe and contract checks. No UE launch, game timings or images."""
import hashlib
import math
from pathlib import Path
import random
import re
import sys
import unittest
from unittest.mock import patch

import numpy as np

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT/"Tools/Verdant/Arbor"), str(ROOT/"Tools")]
import Spruce as plant
import Tissue
import Verify
from WindField import FIELD
from Crown import coverage
with patch.dict(sys.modules, {"unreal": object()}):
    from Fir import _fir

HEADER = (ROOT/"Source/UnwrittenLands/Verdant/Arbor/RedSpruce.h").read_text()
LIMITS = (48000, 10000, 3000, 500)


def digest(mesh):
    h = hashlib.sha256()
    for channel in (mesh.points, mesh.faces, mesh.normals, mesh.colors, mesh.uv):
        h.update(np.asarray(channel, dtype="<f8").tobytes())
    return h.digest()


class Recipe(unittest.TestCase):
    def test_needle_front_faces(self):
        for name in plant.HABITS:
            m = plant.model(name,0)
            idx = np.asarray(m.faces)
            face = idx[np.asarray(m.uv)[idx[:,0],0]>9.5]
            self.assertGreater(len(face),300)
            base,other,tip = np.asarray(m.points)[face].transpose(1,0,2)
            n = np.asarray(m.normals)[face[:,0]]
            normal = np.cross(other-base,tip-base)
            self.assertTrue((np.sum(normal*n,axis=1)<0.).all())
            length = np.linalg.norm(tip-.5*(base+other),axis=1)
            self.assertTrue(((length>=1.)&(length<=1.6)).all())

    def test_tangent_splits(self):
        # An inverted UV triangle shares positions, yet needs two more
        # render vertices on the fold. Keep the count exact for both cases.
        m = plant.Mesh()
        m.faces = [(0,1,2),(1,3,2)]
        m.uv = [(0.,0.),(1.,0.),(0.,1.),(1.,1.)]
        self.assertEqual(Verify.render_vertices(m),4)
        m.uv[-1] = (0.,0.)
        self.assertEqual(Verify.render_vertices(m),6)
        for name,h in plant.HABITS.items():
            bends = 0
            for arm in plant.skeleton(h):
                up = [a[2]<b[2] for a,b in zip(arm.path,arm.path[1:])]
                bends += sum(a!=b for a,b in zip(up,up[1:]))
            mesh = plant.model(name,2)
            self.assertEqual(Verify.render_vertices(mesh),len(mesh.points)+2*bends)

    def test_pinned_bytes(self):
        blob = b"arbor"
        pointer = ("version https://git-lfs.github.com/spec/v1\n"
                   "oid sha256:"+hashlib.sha256(blob).hexdigest()+"\nsize 5\n")
        Verify.check_pointer(pointer,blob,"test")
        for changed in (b"Arbor",blob+b"!",pointer.encode()):
            with self.assertRaises(ValueError):
                Verify.check_pointer(pointer,changed,"test")
        with self.assertRaises(ValueError):
            Verify.check_pointer(pointer.replace("size 5","size 7"),blob,"test")

    def test_valley_identity(self):
        control = ({(1920,1080)}, {"V02-048": (1.,2.,3.)}, "river proof")
        Verify.stations(control,control)
        for trial in ((*control[:2],"other river"), (*control[:2],""),
                      (control[0],{"V02-048": (1.,2.,3.1)},control[2]),
                      (control[0],{"V02-048": (1.,2.)},control[2])):
            with self.assertRaises(ValueError):
                Verify.stations(control,trial)

    def test_receipt_rejects_wrong_controls_and_fallback(self):
        # Parser fixtures, never evidence of actual play.
        def sample(control):
            names = ["SM_RedSpruce_"+n for n in plant.HABITS]+["SM_FirNanite"]
            if control:
                names = [names[-1]]*4
            rows = [f"ARBOR V02 split={i} mesh={n} instances=2 poses=ab00000{i}"
                    for i,n in enumerate(names)]
            return "\n".join(rows+[
                f"ARBOR V02 READY control={int(control)} total=8 digest=84a44bd3",
                "VALLEY_BEGIN", "VALLEY PASS",
                "ARBOR V02 end=travel visible=1 samples=22 stock=1"])
        live = sample(False)
        needle = live.replace("SM_RedSpruce_","SM_RedSpruceC_")
        roots = live.replace("SM_RedSpruce_","SM_RedSpruceD_")
        self.assertEqual(Verify.split(roots,False,roots=True),Verify.split(needle,False,needle=True))
        with self.assertRaises(ValueError):
            Verify.split(needle,False,roots=True)
        with self.assertRaises(ValueError):
            Verify.split(roots,False,needle=True)
        self.assertEqual(Verify.split(needle,False,needle=True),Verify.split(sample(True),True))
        with self.assertRaises(ValueError):
            Verify.split(live,False,needle=True)
        with self.assertRaises(ValueError):
            Verify.split(needle,False)
        self.assertEqual(Verify.split(live,False), Verify.split(sample(True),True))
        for broken in ("end=travel","stock=1","SM_RedSpruce_Gale","total=8","split=2"):
            with self.assertRaises(ValueError):
                Verify.split(live.replace(broken,"end=fallback"),False)
        with self.assertRaises(ValueError):
            Verify.split(live,True)
        self.assertNotEqual(Verify.split(live,False),
                            Verify.split(live.replace("ab000000","ab000007"),False))

    def test_repeat_and_bounds(self):
        hashes = set()
        for name, habit in plant.HABITS.items():
            meshes = [plant.model(name, i) for i in range(4)]
            lo, hi = [], []
            for i, m in enumerate(meshes):
                first = digest(m)
                self.assertNotIn(first, hashes)
                hashes.add(first)
                self.assertEqual(first, digest(plant.model(name, i)))
                self.assertLessEqual(len(m.faces), LIMITS[i])
                xyz = np.asarray(m.points)
                triangles = np.asarray(m.faces)
                self.assertTrue(np.isfinite(xyz).all())
                self.assertEqual(set(triangles.flatten()), set(range(len(xyz))))
                self.assertTrue(np.allclose(np.linalg.norm(m.normals,axis=1), 1.))
                self.assertTrue(np.isfinite(m.uv).all())
                colors = np.asarray(m.colors)
                self.assertTrue(np.all((0. <= colors) & (colors <= 1.)))
                self.assertTrue(np.all(colors[xyz[:,2] < 0,3]==0.))
                a,b,c = xyz[triangles].transpose(1,0,2)
                self.assertGreater(np.linalg.norm(np.cross(b-a,c-a),axis=1).min(), .001)
                tags = (np.asarray(m.uv)[:,0]/2).astype(int)
                self.assertTrue(np.all(np.ptp(tags[triangles],axis=1)==0))
                self.assertGreater(np.count_nonzero(tags==0), 0)
                if i == 0:
                    self.assertGreater(np.count_nonzero(tags==5), 300)
                    self.assertGreater(np.count_nonzero(tags==2), 0)
                    self.assertGreater(np.count_nonzero((tags==1)&(xyz[:,2] < -30.)), 35)
                lo.append(xyz.min(axis=0))
                hi.append(xyz.max(axis=0))
            low = np.floor(np.min(lo,axis=0)-plant.PADDING).astype(int)
            high = np.ceil(np.max(hi,axis=0)+plant.PADDING).astype(int)
            radius = math.ceil(max(math.hypot(x,y) for m in meshes for x,y,z in m.points))
            row, = [line for line in HEADER.splitlines() if f'TEXT("{name}")' in line]
            self.assertIn(f'TEXT("{habit.stage}")', row)
            self.assertEqual([int(v) for v in re.findall(r'-?\d+',row.split("FBox(")[1])[:7]],
                             [*low,*high,radius])
            self.assertIn(f',{habit.stiffness:.2f},'.replace(",0.",",."),row)
            print(name, "triangles", [len(m.faces) for m in meshes], "radius_cm", radius)

    def test_proxy_and_lods(self):
        self.assertIn("EIntent::ExistingProxy", HEADER)
        self.assertIn("CapsuleCenterCm(4.,-2.,199.)", HEADER)
        self.assertIn("CapsuleRadiusCm=16., CapsuleCylinderCm=435.", HEADER)
        sizes = re.search(r'ScreenSizes\[\]=\{([^}]+)', HEADER)[1]
        self.assertEqual(list(map(float,sizes.split(","))), plant.SIZES)
        for name,h in plant.HABITS.items():
            live = list(plant.skeleton(h))
            self.assertTrue(any(b.dead for b in live))
            self.assertTrue(any(not b.dead for b in live))
            self.assertTrue(all(plant.trunk(h,b.path[0][2])==b.path[0] for b in live))
            for i in range(4):
                m = plant.model(name,i)
                # Slice the actual tapered surface. The horizon mesh spans
                # the shaft with two rings on opposite sides of this interval.
                wood = [face for face in m.faces if m.uv[face[0]][0]<=1.]
                triangles = np.asarray(m.points)[wood]
                a = triangles.reshape(-1,3)
                b = np.roll(triangles,1,axis=1).reshape(-1,3)
                for z in (55., 100., 190., 310., 410.):
                    cross = (a[:,2]<z)!=(b[:,2]<z)
                    delta = b[cross]-a[cross]
                    t = (z-a[cross,2])/delta[:,2]
                    xy = a[cross,:2]+t[:,None]*delta[:,:2]
                    radii = np.linalg.norm(xy-[4.,-2.],axis=1)
                    self.assertGreater(len(radii), 5)
                    self.assertLess(max(radii), 23.)
                    self.assertGreater(min(radii), 8.)
        with self.assertRaises(ValueError):
            plant.model("Gale",-1)

    def test_local_bounds_under_wind(self):
        self.assertIn(FIELD,Tissue.SWAY)
        self.assertIn("mul(axes,motion)*smallest/(axisLength*axisLength)",Tissue.SWAY)
        self.assertIn("mul(clamp(inMesh,float3(-34.,-34.,-7.),float3(34.,34.,7.)),axes)",Tissue.SWAY)
        # Row-vector UE transform. Deliberately include extreme, small and
        # nonuniform cases. This validates the math, not the compiled shader.
        randomizer = random.Random(139)
        for _ in range(256):
            f = randomizer.uniform
            a, b = f(0.,math.tau), f(-.054,.054)
            c,s = math.cos(a),math.sin(a)
            d,w = math.cos(b),math.sin(b)
            rotation = np.array([[c,s,0],[-d*s,d*c,w],[w*s,-w*c,d]])
            scale = np.array([f(.21,2.),f(.21,2.),f(.21,2.)])
            axes = scale[:,None]*rotation
            motion = np.array([f(-70,70),f(-70,70),f(-14,14)])
            local = axes@motion*min(scale)/(scale*scale)
            displacement = np.clip(local,[-34,-34,-7],[34,34,7])@axes
            self.assertTrue(np.all(abs(displacement@np.linalg.inv(axes))<plant.PADDING))

    def test_opaque_coverage(self):
        # The Landscape probe only understands its own masks. Disable those
        # explicitly for BOTH recipes. Compare unshaded geometry at rest.
        for name in ("Fir",*plant.HABITS):
            meshes = [_fir(i) if name=="Fir" else plant.model(name,i) for i in range(4)]
            for m in meshes:
                m.uv = [(0.,0.)]*len(m.points)
            ratios, overlap = [], []
            for i in range(6):
                areas = [coverage(m,i*math.pi/6,0.) for m in meshes]
                pairs = list(zip(areas,areas[1:]))
                ratios.append([len(b)/len(a) for a,b in pairs])
                overlap.append([len(a & b)/len(a | b) for a,b in pairs])
            print(name,"LOD area ratios (min/max)",np.round(np.min(ratios,axis=0),3),
                  np.round(np.max(ratios,axis=0),3),"mean IoU",np.round(np.mean(overlap,axis=0),3))
            if name!="Fir":
                self.assertGreater(np.min(ratios),.74)
                self.assertLess(np.max(ratios),1.32)
                self.assertGreater(np.min(overlap),.50)


if __name__=="__main__":
    unittest.main(verbosity=2)

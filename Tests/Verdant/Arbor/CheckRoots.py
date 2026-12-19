"""A1D versus the immutable A1C recipe on the 46 V02 stock poses."""
import subprocess
import unittest

import numpy as np

from CheckNeedle import ROOT, Needle, Verify, poses, world
import Rooted


def collar(h,lod):
    mesh=Rooted.Mesh()
    Rooted.collar(mesh,h,lod,list(Rooted.roots(h)))
    return mesh


def ground(p):
    result=subprocess.run([ROOT/"Saved/ArborSeats/seat.exe","--ground-cm"],
                          input="".join(f"{u} {v}\n" for u,v,_ in p),text=True,
                          capture_output=True,check=True)
    heights=np.fromstring(result.stdout,sep=" ")
    if len(heights)!=len(p) or not np.isfinite(heights).all():
        raise ValueError("missing fitted terrain")
    return heights


def endpoints(h):
    # The C recipe emits one primary tube followed by its two forks.
    m=Needle.Mesh()
    Needle.bole(m,h,0)
    base=next(i for i,uv in enumerate(m.uv) if uv[0]>=2.)
    old,new,ring=[],[],[]
    for root in Rooted.roots(h):
        skin=Rooted.Mesh()
        Rooted.filaments(skin,root,0)
        # C has 6x14 main vertices then two 3x7 forks. Last ring's
        # unduplicated samples recover its station even on a tilted site.
        for j,(rows,sides) in enumerate(((6,13),(3,6),(3,6))):
            base+=rows*(sides+1)
            old.append(np.mean(m.points[base-sides-1:base-1],axis=0))
            if j==0:
                new.append(root.path[-1])
                ring.extend(skin.points[81:90])
            else:
                new.append(root.forks[j-1])
                end=90+24*j
                ring.extend(skin.points[end-6:end])
        if len(skin.points)!=138:
            raise ValueError("terminal topology changed")
        for lod,count in ((1,6),(2,5)):
            shorter=Rooted.Mesh()
            Rooted.filaments(shorter,root,lod)
            ring.extend(shorter.points[-count:])
    if base!=len(m.points) or not np.allclose(old,new,atol=.0001):
        raise ValueError("stock root stations changed")
    return np.asarray(old),np.asarray(ring)


class RootTest(unittest.TestCase):
    def test_all_seats(self):
        rows=poses()
        self.assertEqual(len(rows),46)
        for k,(name,h) in enumerate(Rooted.HABITS.items()):
            old,new=endpoints(h)
            seats=rows[rows[:,2]==k]
            trials=[np.vstack([world(t,p) for t in seats]) for p in (old,new)]
            baseline,updated=[ground(p)-p[:,2] for p in trials]
            print(name,"C exposed tip centres",int((baseline<0.).sum()),"D end-ring samples",
                  len(updated),"shallowest cm",round(updated.min(),3))
            self.assertGreater(updated.min(),2.)

    def test_geometry_and_contacts(self):
        for name,h in Rooted.HABITS.items():
            tiers=[Rooted.model(name,i) for i in range(4)]
            stock=[Needle.model(name,i) for i in range(4)]
            self.assertEqual(vars(tiers[3]),vars(stock[3]))
            print(name,"triangles",[len(m.faces) for m in tiers],
                  "render vertices",[Verify.render_vertices(m) for m in tiers])
            def bounds(ms):
                points=np.concatenate([m.points for m in ms])
                return (np.floor(points.min(axis=0)-Rooted.PADDING),np.ceil(points.max(axis=0)+Rooted.PADDING))
            self.assertTrue(np.array_equal(bounds(tiers),bounds(stock)))
            for lod,m in enumerate(tiers[:3]):
                self.assertEqual(vars(m),vars(Rooted.model(name,lod)))
                self.assertLess(len(m.faces),(22000,7000,2900)[lod])
                for level in (m,stock[lod]):
                    self.assertTrue(np.isfinite(level.points).all())
                # Exact source shaft and splintered leader above the flare.
                old=Rooted.Mesh()
                Rooted.bole(old,h,lod)
                new=collar(h,lod)
                size=(48,19,10)[lod]+1
                start=(4 if lod<2 else 2)*size
                end=next(i for i,uv in enumerate(old.uv) if uv[0]>=2.)
                for key in ("points","uv","normals","colors"):
                    self.assertEqual(vars(new)[key][start-end:],vars(old)[key][start:end])
                    def foliage(mesh):
                        return [v for v,uv in zip(vars(mesh)[key],mesh.uv) if uv[0]>=5.5]
                    self.assertEqual(foliage(m),foliage(stock[lod]))
                self.assertTrue(all(c[3]==0. for c in new.colors))
                xyz=np.asarray(m.points)
                ids=np.asarray(m.faces)
                a,b,c=xyz[ids].transpose(1,0,2)
                normals=np.asarray(m.normals)
                self.assertTrue(np.allclose(np.linalg.norm(normals,axis=1),1.))
                self.assertTrue(np.array_equal(np.unique(ids),np.arange(len(xyz))))
                tags=(np.asarray(m.uv)[:,0]/2).astype(int)
                self.assertFalse(np.ptp(tags[ids],axis=1).any())
                cross=np.cross(b-a,c-a)
                self.assertGreater(np.linalg.norm(cross,axis=1).min(),.0001)
                bark=(tags[ids[:,0]]==0)&(a[:,2]<435.)
                self.assertTrue(((cross*normals[ids].mean(axis=1)).sum(axis=1)[bark]<0.).all())
                self.assertFalse(np.asarray(m.colors)[(tags==0)&(xyz[:,2]<435.),3].any())
                # Conservative player-side radial envelope of the lower
                # shaft, exposed roots and stubs in the stock local frame.
                radius=np.linalg.norm(xyz[:,:2]-[4.,-2.],axis=1)
                for z0,z1,limit in ((8.,16.,40.),(16.,55.,28.),(55.,135.,76.)):
                    self.assertLess(radius[(xyz[:,2]>=z0)&(xyz[:,2]<z1)].max(),limit)

    def test_hanger_silhouettes(self):
        for h in Rooted.HABITS.values():
            for b in Rooted.limbs(h):
                if not b.dead or b.path[0][2]>435.:
                    continue
                meshes=[Rooted.Mesh() for _ in range(3)]
                for i,m in enumerate(meshes):
                    Rooted.deadwood(m,h,b,i)
                if meshes[1].faces:
                    self.assertEqual(len(meshes[2].faces),6)
                    # Middle and far tapers share the terminal station.
                    self.assertTrue(np.allclose(np.mean(meshes[1].points[-5:-2],axis=0),
                                                np.mean(meshes[2].points[-4:-1],axis=0),atol=.3))


if __name__=="__main__":
    unittest.main(verbosity=2)

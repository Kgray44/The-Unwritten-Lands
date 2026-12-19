"""A2G. Offline survey replay and V02-path geometry, never a rendered result."""
import math
import re
import unittest

import numpy as np

from CheckNeedle import ROOT, Needle, poses, world
from Crown import coverage
import GroveMaple as grove

HEADER = (ROOT/"Source/UnwrittenLands/Verdant/Arbor/MixedGrove.h").read_text()
# First leg of 106-ValleyLiveA. The camera returns over these same poses.
PATH = [(1109.,1005.232,-1.246,-4.759),(1330.667,988.37,-1.361,-4.796),
        (1552.333,971.507,-1.499,-4.841),(1774.,954.644,-1.669,-4.897),
        (1995.667,937.781,-1.882,-4.966),(2217.333,920.918,-2.158,-5.056),
        (2439.,904.055,-2.528,-5.176)]


def in_view(points,x,z,yaw,pitch):
    # Fraction of vertices in the undistorted frustum, ignoring occlusion.
    a,b=np.radians((yaw,pitch))
    right=np.array([-math.sin(a),math.cos(a),0.])
    front=np.array([math.cos(a)*math.cos(b),math.sin(a)*math.cos(b),math.sin(b)])
    p=points-[x,57.,z]
    half_width=(p@front)*math.tan(math.radians(41.5))
    return np.mean((abs(p@right)<half_width)&(abs(p@np.cross(front,right))<half_width*9./16.))


def section(m,z):
    xyz=np.asarray(m.points)[[f for f in m.faces if m.uv[f[0]][0]<=1.]]
    a=xyz.reshape(-1,3)
    b=np.roll(xyz,1,axis=1).reshape(-1,3)
    cross=(a[:,2]<z)!=(b[:,2]<z)
    d=b[cross]-a[cross]
    xy=a[cross,:2]+d[:,:2]*((z-a[cross,2])/d[:,2])[:,None]
    return np.linalg.norm(xy-[4.,-2.],axis=1)


class GroveTest(unittest.TestCase):
    def test_foot_and_sightlines(self):
        rows=poses()
        self.assertEqual(list(np.bincount(rows[:,3].astype(int))),[44,1,1])
        self.assertEqual([int(v) for v in np.bincount(rows[rows[:,3]==0,2].astype(int))],[15,18,11])
        for i,name in enumerate(grove.HABITS):
            t,=rows[rows[:,3]==i+1]
            self.assertEqual(tuple(t[:3]),((1,-2,0),(9,3,0))[i])
            tiers=[grove.model(name,k) for k in range(4)]
            data=np.concatenate([m.points for m in tiers])
            low=np.floor(data.min(axis=0)-grove.PADDING).astype(int)
            high=np.ceil(data.max(axis=0)+grove.PADDING).astype(int)
            radius=math.ceil(np.linalg.norm(data[:,:2],axis=1).max())
            row,=[s for s in HEADER.splitlines() if f'TEXT("{name}")' in s]
            self.assertIn("EIntent::ExistingProxy",row)
            self.assertEqual([int(v) for v in re.findall(r'-?\d+',row.split("FBox(")[1])[:7]],
                             [*low,*high,radius])
            self.assertLess(np.linalg.norm(data[data[:,2]<55.,:2],axis=1).max(),100.)
            # Test the complete padded triangle extent, including overhang.
            # Preserve the 2.28 m margin beside the cleared strip below
            # a plane 3 m above the highest recorded eye. The walking
            # segment itself must be outside the whole wind box in X.
            delta=world(t,np.diag(grove.PADDING))-t[4:7]
            motion=np.sum(abs(delta),axis=0)
            points=world(t,data)
            edge=(1 if i else -1)*points[:,1]
            if i:
                self.assertGreater(points[:,0].min()-motion[0],PATH[-1][0])
            else:
                self.assertLess(points[:,0].max()+motion[0],PATH[0][0])
            self.assertGreater(edge.min()-motion[1],0.)
            for m in tiers:
                tri=world(t,np.asarray(m.points))[np.asarray(m.faces)]
                near=np.min(abs(tri[:,:,1]),axis=1)-motion[1]<=228.
                if near.any():
                    self.assertGreater(tri[near,:,2].min()-motion[2],max(p[1] for p in PATH)+300.)
            close=world(t,np.asarray(tiers[0].points))
            forward=max(in_view(close,*pose) for pose in PATH)
            x,z,*_=PATH[-1 if i else 0]
            oblique=in_view(close,x,z,52. if i else -130.,16. if i else 23.)
            print(name,"wind to y=0 cm",round(edge.min()-motion[1],1),
                  "peak path / proposed oblique vertex fraction",round(forward,3),round(oblique,3))
            self.assertGreater(oblique,.65)
            for lod,m in enumerate(tiers):
                self.assertEqual(vars(m),vars(grove.model(name,lod)))
                self.assertTrue(np.isfinite(m.points).all())
                self.assertTrue(np.allclose(np.linalg.norm(m.normals,axis=1),1.))
                p=np.asarray(m.points)
                tag=(np.asarray(m.uv)[:,0]/2).astype(int)
                flex=np.asarray(m.colors)[:,3]
                self.assertFalse(flex[(tag==0)|(p[:,2]<220.)].any())
                self.assertGreater(p[tag>=3,2].min(),245.)
                self.assertGreaterEqual(len(m.faces),400)
                self.assertLess(len(m.faces),(26000,7500,2700,525)[lod])
                idx=np.asarray(m.faces)
                self.assertTrue(np.array_equal(np.unique(idx),np.arange(len(p))))
                self.assertTrue((np.ptp(tag[idx],axis=1)==0).all())
                a,b,c=p[idx].transpose(1,0,2)
                area=np.cross(b-a,c-a)
                self.assertGreater(np.linalg.norm(area,axis=1).min(),.001)
                leaves=tag[idx[:,0]]==5
                if not lod:
                    self.assertEqual(leaves.sum(),(90,150)[i]*38)
                    n=np.array(m.normals)[idx[:,0]]
                    self.assertTrue(((area*n).sum(axis=1)[leaves]<0.).all())
                for height in (55.,100.,190.,310.,410.):
                    r=section(m,height)
                    self.assertGreater(len(r),5)
                    self.assertTrue(11.<r.min()<=r.max()<23.,(name,lod,height,r.min(),r.max()))

    def test_silhouettes(self):
        base=Needle.model("Spire",0)
        base.uv=[(0.,0.)]*len(base.points)
        views=[(j*math.pi/6.,a) for a in (0.,.32) for j in range(6)]
        evergreen=[coverage(base,*v) for v in views]
        others=[]
        for name in grove.HABITS:
            meshes=[grove.model(name,k) for k in range(4)]
            for m in meshes:
                m.uv=[(0.,0.)]*len(m.points)
            silhouettes=[[coverage(m,*v) for v in views] for m in meshes]
            others.append(silhouettes[0])
            ratios,overlap=[],[]
            for first,second in zip(silhouettes,silhouettes[1:]):
                for a,b in zip(first,second):
                    ratios.append(len(b)/len(a))
                    overlap.append(len(a&b)/len(a|b))
            shared=max(len(a&b)/len(a|b) for a,b in zip(evergreen,silhouettes[0]))
            print(name,"area",round(min(ratios),3),round(max(ratios),3),
                  "min overlap",round(min(overlap),3),"max with Spire",round(shared,3))
            self.assertGreater(min(ratios),.77)
            self.assertLess(max(ratios),1.26)
            self.assertGreater(min(overlap),.64)
            self.assertLess(shared,.74)
        shared=max(len(a&b)/len(a|b) for a,b in zip(*others))
        print("max Vault vs Reach",round(shared,3))
        self.assertLess(shared,.75)


if __name__=="__main__":
    unittest.main(verbosity=2)

import unittest
import itertools
from collections import Counter
from pathlib import Path
BASE=Path(__file__).resolve().parents[3]/"Source/UnwrittenLands/WildwoodStudio"
def cell_model(level,neighbors):
    # Independent portable integer-lattice model of AdaptiveSegments and
    # regular/fan emission; no native renderer or collision is implied.
    q=1<<level;step=8//q;triangles=[]
    for j in range(q):
        for k in range(q):
            x0,y0=k*step,j*step;x1,y1=x0+step,y0+step
            seg=[max(1,(1<<neighbors[0])//q) if k==0 else 1,
                 max(1,(1<<neighbors[1])//q) if j==q-1 else 1,
                 max(1,(1<<neighbors[2])//q) if k==q-1 else 1,
                 max(1,(1<<neighbors[3])//q) if j==0 else 1]
            a,b,c,d=(x0,y0),(x0,y1),(x1,y1),(x1,y0)
            if sum(seg)==4:triangles.extend(((a,b,c),(a,c,d)));continue
            rim=[]
            for aa,bb,n in zip((a,b,c,d),(b,c,d,a),seg):
                rim.extend((aa[0]+(bb[0]-aa[0])*z//n,aa[1]+(bb[1]-aa[1])*z//n) for z in range(n))
            center=(x0+step//2,y0+step//2)
            triangles.extend((center,rim[i],rim[(i+1)%len(rim)]) for i in range(len(rim)))
    return triangles

class AdaptiveSourceTest(unittest.TestCase):
    def test_one_physical_surface_no_overlay(self):
        s=(BASE/"StudioWorld.cpp").read_text()
        self.assertEqual(s.count("Surface->CreateMeshSection_LinearColor"),1)
        self.assertIn("Run.Mesh.Query(X,Y)",s)
        self.assertIn("MeshVertices[std::size_t(K)]",s)
        self.assertIn("ValidateAdaptiveCollision(Run,Plan,*Surface)",s)
        self.assertIn("Tile->MaxSeatDeltaCm>1.5",s)
        self.assertNotIn("Run.Heights",s)
        self.assertNotIn("Run.WaterLevels",s)
    def test_all_243_local_level_and_neighbor_combinations(self):
        for level,*neighbors in itertools.product(range(3),repeat=5):
            tris=cell_model(level,neighbors);area=0;edges=Counter()
            for a,b,c in tris:
                signed=(b[0]-a[0])*(c[1]-a[1])-(c[0]-a[0])*(b[1]-a[1])
                self.assertLess(signed,0);area-=signed/2
                for x,y in ((a,b),(b,c),(c,a)):edges[tuple(sorted((x,y)))]+=1
            self.assertEqual(area,64)
            for (a,b),count in edges.items():
                border=a[0]==b[0] and a[0] in (0,8) or a[1]==b[1] and a[1] in (0,8)
                self.assertEqual(count,1 if border else 2)
            for side in range(4):
                desired=1<<max(level,neighbors[side])
                def is_edge(a,b):
                    axis=0 if side in (0,2) else 1
                    value=0 if side in (0,3) else 8
                    return a[axis]==b[axis]==value
                selected=[(a,b) for a,b in edges if is_edge(a,b)]
                self.assertEqual(len(selected),desired)
                self.assertTrue(all(abs(a[0]-b[0])+abs(a[1]-b[1])==8//desired for a,b in selected))

    def test_bounded_plan_and_real_relief_contract(self):
        mesh=(BASE/"StudioAdaptiveMesh.h").read_text()
        terrain=(BASE/"StudioTerrain.h").read_text()
        field=(BASE/"StudioAdaptiveField.h").read_text()
        self.assertIn("StudioAdaptiveTriangleBudget=1'500'000",field)
        self.assertIn("M.I.size()!=Plan.Triangles*3",mesh)
        self.assertIn("AdaptiveSegments",mesh)
        self.assertIn("Start[Cell+1]",mesh)
        self.assertIn("R.FineReliefM*fine*scale",terrain)
        self.assertIn("FineReliefM=0.",terrain)
        self.assertIn("FineReliefM>.08",terrain)
if __name__=="__main__":unittest.main()

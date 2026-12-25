import importlib.util
import pathlib
import unittest
p=pathlib.Path(__file__).resolve().parents[2]/"Tools/WildwoodStudio/ClovirenBladePartition.py"
spec=importlib.util.spec_from_file_location("blade_partition",p)
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
def c(x,y,z):return {"p":[x,y,z],"normal":[0,0,1],"uv":[[0,0]]}
class TestPartition(unittest.TestCase):
    def test_exact_components_and_stable_roster_ordinals(self):
        a=[c(0,0,0),c(1,0,1),c(0,1,1)];b=[c(4,0,-1),c(5,0,1),c(4,1,1)]
        d=[c(1,0,1),c(0,1,1),c(1,1,2)]
        rows,ordinals=m.partition([a,b,d],[[4,0,-1],[0,0,0]])
        self.assertEqual(ordinals,[1,0,1]);self.assertEqual([r["triangles"] for r in rows],[1,2])
    def test_ambiguous_and_missing_roots_rejected(self):
        a=[c(0,0,0),c(1,0,1),c(0,1,1)];b=[c(4,0,-1),c(5,0,1),c(4,1,1)]
        for roots in ([[0,0,0],[1,0,1]],[[0,0,0]],[[1,0,1],[4,0,-1]]):
            with self.assertRaises(RuntimeError):m.partition([a,b],roots)
if __name__=="__main__":unittest.main()

import unittest
from AlderMotion import controls,offset,validate_graph_plan,authored_turns,authored_downwind

def w(x,y,z,mask=1.,ratio=1.,time=.8,seed=.13):
    return offset((x,y,z),0.,2000.,500.,mask,ratio,(60.,20.,3.),(1.,0.),time,seed)

class AlderMotionTests(unittest.TestCase):
    def test_roots_fixed_and_calm(self):
        self.assertEqual(w(100,0,0),(0,0,0))
        self.assertEqual(w(100,0,40),(0,0,0))
        self.assertEqual(w(100,300,1700,ratio=0),(0,0,0))
    def test_progressive_trunk_bend_not_whole_rigid_rotation(self):
        a,b,c=[controls(z,0,2000,0,0,1)[0] for z in (200,900,1800)]
        self.assertLess(a,b);self.assertLess(b,c)
        self.assertGreater(c/b,2.0)
    def test_branch_mask_respected_and_spatial_flutter(self):
        self.assertNotEqual(w(300,100,1500),w(300,100,1500,mask=0))
        self.assertNotEqual(w(300,100,1500),w(-300,-100,1500))
        self.assertNotEqual(w(300,100,1500),w(300,100,1500,time=1.1))
        self.assertNotEqual(w(300,100,1500),w(300,100,1500,seed=.4))
    def test_bounded_fine_motion(self):
        a=w(300,100,1800,mask=1,ratio=2)
        b=w(300,100,1800,mask=0,ratio=2)
        self.assertLess(sum((x-y)**2 for x,y in zip(a,b))**.5,10.)
    def test_exact_authored_direction_axis_inversion(self):
        from math import hypot
        for x,y in ((1,0),(0,1),(-1,0),(0,-1),(3,-4)):
            a,b=authored_downwind(authored_turns(x,y))
            self.assertAlmostEqual(a,x/hypot(x,y),places=7)
            self.assertAlmostEqual(b,y/hypot(x,y),places=7)
    def test_native_plan_requires_exact_graph_and_output_wire(self):
        import copy
        nodes=[{"node":"out","class":"MaterialExpressionFunctionOutput","inputs":[["A","old",""]]},
               {"node":"mask","class":"MaterialExpressionVertexColor","inputs":[]},
               {"node":"dir", "class":"MaterialExpressionAppendVector","inputs":[]},
               {"node":"strength","class":"MaterialExpressionCollectionParameter","inputs":[]}]
        a={"graphs":[{"package":"/Game/source/MF_SimpleWind","source_sha256":"exact","runtime_sha256":"exact","nodes":nodes}]}
        p={"simple_sha256":"exact","output":{"node":"out","class":nodes[0]["class"],"input":"A","source":"old","source_pin":""},
           "branch":{"node":"mask","class":nodes[1]["class"]},"direction":{"node":"dir","class":nodes[2]["class"]},
           "strength":{"node":"strength","class":nodes[3]["class"]},"direction_units":"turns","author_strength_default":1.}
        self.assertTrue(validate_graph_plan(a,p))
        for key,value in (("simple_sha256","bad"),("direction_units","guessed")):
            q=copy.deepcopy(p);q[key]=value
            with self.assertRaises(AssertionError):validate_graph_plan(a,q)
        q=copy.deepcopy(p);q["output"]["source"]="different"
        with self.assertRaises(AssertionError):validate_graph_plan(a,q)
if __name__=="__main__":unittest.main()

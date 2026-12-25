from pathlib import Path
import unittest,importlib.util,sys,numpy as np
p=Path(__file__).with_name("BermudaPatchAssembly.py")
spec=importlib.util.spec_from_file_location("BermudaPatchAssembly",p);m=importlib.util.module_from_spec(spec);sys.modules[spec.name]=m;spec.loader.exec_module(m)

class TestBermudaPatch(unittest.TestCase):
    def setUp(self):
        # Synthetic two-triangle square; tests only algorithm, not actual source proof.
        B=m.Blade
        v=np.array([[-.002,-.002,0.],[.002,-.002,0.],[.002,.002,.1],[-.002,.002,.1]])
        tri=np.array([[0,1,2],[0,2,3]])
        uv=np.array([[[0,0],[1,0],[1,1]],[[0,0],[1,1],[0,1]]],float)
        n=np.tile([0.,0.,1.],(2,3,1))
        self.source={"grass_bermuda_01_"+k:B(k,v.copy(),tri.copy(),uv.copy(),n.copy(),0.) for k,_ in m.HEALTHY}
    def test_deterministic_and_bounded_native_roots(self):
        a,t=m.plan(1042,.018,self.source,100)
        b,u=m.plan(1042,.018,self.source,100)
        self.assertEqual(a,b);self.assertEqual(t,u);self.assertEqual(t,2*len(a));self.assertLessEqual(t,100)
        self.assertEqual(len({(x["x_px"],x["y_px"]) for x in a}),len(a))
        self.assertTrue(all(abs(x["x_px"]*m.STEP_M)<.25 and abs(x["y_px"]*m.STEP_M)<.25 for x in a))
        with self.assertRaises(ValueError):m.plan(42,.002,self.source)
    def test_alpha_and_true_overlap_union(self):
        src=next(iter(self.source.values()))
        full=np.ones((16,16),np.float32);empty=np.zeros_like(full)
        xy,s,M=m.silhouette(src,full,0);_,_,Z=m.silhouette(src,empty,0)
        self.assertTrue(M.any());self.assertEqual(int(Z.sum()),0)
        k=next(iter(self.source));r={"source":k,"yaw":0,"x_px":0,"y_px":0}
        a=m.measure([r],{(k,0):(xy,s,M)});b=m.measure([r,r],{(k,0):(xy,s,M)})
        self.assertEqual(a["projected_masked_union_m2"],b["projected_masked_union_m2"])
        self.assertAlmostEqual(b["overlap_fraction"],.5);self.assertFalse(b["optical_native_claim"])
if __name__=="__main__":unittest.main()

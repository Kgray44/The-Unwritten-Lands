import math,unittest
import numpy as np
from WindRendered import summarize
from WindRenderedRigid import analyze,verdict,projected_bands

def correspondence(rotation=0.,different=False):
    pivot=np.array((100.,300.));angle=math.radians(rotation);c,s=math.cos(angle),math.sin(angle)
    R=np.array([[c,-s],[s,c]])
    result={}
    for k,(x,y) in {"root":(100,300),"trunk_low":(100,240),"trunk_high":(100,170),"crown_left":(45,75),"crown_right":(155,75)}.items():
        rows=[]
        for a in range(-12,13,6):
            for b in range(-12,13,6):
                p=np.array((x+a,y+b));q=R@(p-pivot)+pivot
                if different and k.startswith("crown"):
                    # Different branch patches move by different amounts on
                    # both sides; lower trunk remains anchored.
                    q=q+np.array((a*.30+(5 if k=="crown_left" else -5),b*.18))
                dx,dy=q-p;rows.append((p[0],p[1],dx,dy,.99))
        result[k]=rows
    return result

class RigidMotion(unittest.TestCase):
    def test_stationary_root_rigid_pivot_is_not_differential(self):
        calm=analyze(correspondence())
        rotated=correspondence(rotation=4.)
        old=summarize(rotated["crown_left"])
        self.assertGreater(old["nonrigid_residual_p90_px"],.5)
        new=analyze(rotated)
        self.assertLess(new["global_residuals"]["crown_left"]["p90_px"],1.e-8)
        self.assertLess(new["anchored_residuals"]["crown_right"]["p90_px"],1.e-8)
        self.assertEqual(verdict([calm],[new]),"RIGID_OR_UNMEASURED_CROWN")
    def test_branch_deformation_with_anchored_root(self):
        calm=analyze(correspondence())
        actual=analyze(correspondence(different=True))
        self.assertEqual(verdict([calm],[actual]),"DIFFERENTIAL_CROWN_MOTION_OBSERVED")
    def test_native_low_and_high_trunk_projection_separate(self):
        bands=projected_bands(("asset","calm","800,700","800,100","600,330","1000,330","1600,900","0,0,0,0,0","90"))
        self.assertGreater(bands["trunk_low"][1],bands["trunk_high"][1])
    def test_missing_band_and_root_movement_fail(self):
        a=correspondence();a["crown_right"]=[]
        self.assertEqual(analyze(a)["status"],"INSUFFICIENT_TEXTURE")
        b=correspondence(different=True);b["root"]=[(x,y,dx+3,dy,s) for x,y,dx,dy,s in b["root"]]
        self.assertEqual(verdict([analyze(correspondence())],[analyze(b)]),"ROOT_NOT_STABLE")
if __name__=="__main__":unittest.main()

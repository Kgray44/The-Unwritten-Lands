"""Portable synthetic surface-projection / plant-mask / motion admission tests."""
import unittest
import numpy as np
import FernFrondWitness as F
from PIL import Image

def texture():
    rng=np.random.default_rng(777)
    a=rng.integers(40,120,(128,128),dtype=np.int16)
    rgb=np.stack((a*.55,a*1.8,a*.4),axis=-1).astype(np.float32)
    gray=np.asarray(Image.fromarray(rgb.astype(np.uint8)).convert("L"),dtype=np.float32)
    return gray,rgb

class Fixture(unittest.TestCase):
    def test_missing_and_mismatched_native_geometry(self):
        self.assertIsNone(F.projection("old receipt: only one contact","asset.fern_02_a"))
        self.assertFalse(F.measure([],None)["observed"])
        p="LANTERN_WIND_FERN_PROJECTION asset=asset.fern_02_a state={} lod=0 triangles=256 contact=824,603 fronds=520,550;970,625"
        text=p.format("calm")+"\n"+p.format("breeze")
        self.assertEqual(F.projection(text,"asset.fern_02_a",[(824.,603.)])["fronds"],[(520.,550.),(970.,625.)])
        for bad in (text.replace("state=breeze","state=calm"),text.replace("fronds=520,550","fronds=521,550",1),text.replace("contact=824,603","contact=0,1")):
            with self.assertRaises(ValueError):F.projection(bad,"asset.fern_02_a")
        with self.assertRaises(ValueError):F.projection(text,"asset.fern_02_a",[(820.,603.)])
    def test_untextured_or_brown_ground_rejected(self):
        a,ra=texture()
        # Bare terrain can have strong grayscale texture; it must not be
        # accepted just because the native source point projects there.
        soil=np.stack((ra[:,:,1],ra[:,:,0],ra[:,:,2]),axis=-1)
        positions=[(28,28),(28,75),(75,28),(75,75)]
        self.assertEqual(F.patch_pairs(a,a,soil,soil,positions,True)["status"],"INSUFFICIENT_TEXTURE")
        self.assertEqual(F.patch_pairs(a,a,ra,soil,positions,False)["status"],"INSUFFICIENT_TEXTURE")
    def test_stable_contact_and_lateral_motion_keep_existing_patch_gate(self):
        a,ra=texture()
        points=[(28,28),(28,75),(75,28),(75,75),(45,45)]
        root=F.patch_pairs(a,a,ra,ra,points,True)
        self.assertEqual(root["status"],"MEASURED");self.assertEqual(root["p90_motion_px"],0)
        shifted=np.roll(a,3,axis=1);rgb=np.roll(ra,3,axis=1)
        frond=F.patch_pairs(a,shifted,ra,rgb,points,False)
        self.assertEqual(frond["status"],"MEASURED");self.assertAlmostEqual(frond["p90_motion_px"],3.)
        self.assertEqual(F.patch_pairs(a,a,ra,ra,points[:1],True)["status"],"INSUFFICIENT_TEXTURE")
        self.assertEqual(F.patch_pairs(a,a,ra,ra,[(28,28),(29,29),(30,30),(31,31)],True)["status"],"INSUFFICIENT_TEXTURE")
if __name__=="__main__":unittest.main()

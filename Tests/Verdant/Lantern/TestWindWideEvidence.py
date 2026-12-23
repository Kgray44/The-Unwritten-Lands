from pathlib import Path
from tempfile import TemporaryDirectory
import unittest,numpy as np
from PIL import Image
from WindWideEvidence import measure_pair
class WideMotion(unittest.TestCase):
    def test_wide_detects_actual_large_texture_displacement_without_relabel(self):
        with TemporaryDirectory() as d:
            d=Path(d);a=np.random.default_rng(72).integers(0,255,(160,160),dtype=np.uint8);b=a.copy()
            b[25:100,38:138]=a[25:100,20:120]
            for x,data in ((d/"a.png",a),(d/"b.png",b)):Image.fromarray(data).save(x)
            r=measure_pair(d/"a.png",d/"b.png",{"crown":(45,32,127,95)})
            self.assertEqual(r["crown"]["wide"]["median_dx_dy"],[18.,0.])
            self.assertTrue(r["crown"]["narrow"]["status"]=="INSUFFICIENT_TEXTURE" or r["crown"]["narrow"]["median_dx_dy"]!=[18.,0.])
if __name__=="__main__":unittest.main()

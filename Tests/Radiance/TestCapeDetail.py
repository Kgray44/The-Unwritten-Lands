import sys
from pathlib import Path
import unittest

import numpy as np
from PIL import Image

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
from CapeDetail import sample, detail


class Detail(unittest.TestCase):
    def test_pixel_centres(self):
        x = np.indices((32,32))[1].astype(np.uint8)
        im = Image.fromarray(np.stack([x,x,x],axis=2))
        self.assertAlmostEqual(sample(im,(12.5,16.5))[4,4],12.)
        self.assertAlmostEqual(sample(im,(12.75,16.5))[4,4],12.25)
        with self.assertRaises(ValueError):
            sample(im,(2.,6.))

    def test_translation_and_ghost(self):
        a = np.zeros((32,32,3),dtype=np.uint8)
        a[9:16,11:15,:] = 160
        b = np.roll(a,3,axis=1)
        old = sample(Image.fromarray(a),(13.,13.))
        new = sample(Image.fromarray(b),(16.,13.))
        mixed = sample(Image.fromarray(a//2+b//2),(16.,13.))
        self.assertAlmostEqual(detail(old,new)[0],1.)
        self.assertLess(detail(old,mixed)[0],.9)
        self.assertLess(detail(old,mixed)[2],detail(old,new)[2])

    def test_uniform_is_inconclusive(self):
        a = np.zeros((9,9))
        self.assertEqual(detail(a,a+3),(None,0.,0.))
        with self.assertRaises(ValueError):
            detail(a,a[1:])

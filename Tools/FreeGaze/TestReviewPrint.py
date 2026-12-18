import unittest

import numpy as np

from ReviewPrint import compare


class ReviewTest(unittest.TestCase):
    def test_match_and_edge_location(self):
        tiles=np.arange(720).reshape(240,3)/720.
        plain=np.zeros((128,128,3),dtype=np.int16)
        plain[:,64:]=210
        marked=plain.copy()
        marked[:,63,:]=(0,255,255)
        compare(tiles,tiles+.002,plain,marked)
        with self.assertRaises(AssertionError):
            compare(tiles,tiles[::-1],plain,marked)
        with self.assertRaisesRegex(AssertionError,"Missing detail"):
            compare(tiles,tiles,plain,plain)
        marked=plain.copy()
        marked[:,14,:]=(0,255,255)
        with self.assertRaisesRegex(AssertionError,"outside edges"):
            compare(tiles,tiles,plain,marked)

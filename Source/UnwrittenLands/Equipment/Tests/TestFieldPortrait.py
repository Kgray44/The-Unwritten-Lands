"""Synthetic eye-plane receipt rejection, independent of the gameplay trial."""
import unittest
from CheckFieldPair import check_eye


class Portrait(unittest.TestCase):
    row = ("FIELD_SITTER cm=184.135\nFIELD_EYE target=176.210 head=184.010 "
           "offAxis=0.220 lens=176.100\nFIELD_INPUT +LeftMouseButton ")

    def test_eye(self):
        self.assertEqual(check_eye(self.row,176.2),(176.21,184.01))

    def test_misses(self):
        for log,saved in ((self.row,184.1),(self.row,170.2),(self.row.replace("0.220","2.2"),176.2),
                          (self.row.replace("176.100","184.100"),176.2),(self.row.replace("184.010","177.010"),176.2),
                          (self.row.replace("176.210","nan"),176.2),(self.row+self.row,176.2),
                          ("FIELD_INPUT +LeftMouseButton "+self.row.split("FIELD_INPUT")[0],176.2)):
            with self.subTest(log=log,saved=saved),self.assertRaises((ValueError,AssertionError)):
                check_eye(log,saved)

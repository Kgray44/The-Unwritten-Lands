"""Synthetic eye-plane receipt rejection, independent of the gameplay trial."""
import unittest
from CheckFieldPair import check_eye


class Portrait(unittest.TestCase):
    row = ("FIELD_SITTER cm=184.135\nFIELD_EYE target=176.210 head=184.010 "
           "offAxis=0.220 lens=176.100\nFIELD_INPUT +LeftMouseButton shift=0\n"
           "FIELD_IRIS pick=0 a=176.2000,0.2500 b=176.2100,5.9000 head=184.0000 applied=1 focus=176.2000\n"
           "FIELD_LENS mm=105.0")

    def test_eye(self):
        self.assertEqual(check_eye(self.row,176.2),(176.21,184.01))

    def test_shutter(self):
        for old,new in (("pick=0","pick=1"),("applied=1","applied=0"),("focus=176.2","focus=176.5"),
                        ("a=176.2","a=170.2"),("b=176.2","b=201.2"),("5.9000","0.3000"),
                        ("head=184.0000","head=192.0000"),("FIELD_IRIS","FIELD_LENS mm=105 FIELD_IRIS")):
            with self.subTest(old=old),self.assertRaises((AssertionError,ValueError)):
                check_eye(self.row.replace(old,new),176.2)
        before,after=self.row.split("FIELD_IRIS")
        with self.assertRaises((AssertionError,ValueError)):
            check_eye("FIELD_IRIS"+after+before+"FIELD_LENS mm=105.0",176.2)

    def test_misses(self):
        for log,saved in ((self.row,184.1),(self.row,170.2),(self.row.replace("0.220","2.2"),176.2),
                          (self.row.replace("176.100","184.100"),176.2),(self.row.replace("184.010","177.010"),176.2),
                          (self.row.replace("176.210","nan"),176.2),(self.row+self.row,176.2),
                          ("FIELD_INPUT +LeftMouseButton "+self.row.split("FIELD_INPUT")[0],176.2)):
            with self.subTest(log=log,saved=saved),self.assertRaises((ValueError,AssertionError)):
                check_eye(log,saved)

"""Single walk extraction rejects foreign and malformed reef records."""
import unittest
import Sites


class TestSites(unittest.TestCase):
    def test_rejections(self):
        lines=["LANDSCAPE reef=Arch xy_cm=0,13040 yaw_mdeg=12010 permille=840 key=4c4c010700001901 digest=12345678",
               "LANDSCAPE reef=Stack xy_cm=14000,0 yaw_mdeg=0 permille=870 key=4c4c010700000001 digest=12345678",
               "LANDSCAPE shot=1900 ready=1 digest=12345678","LANDSCAPE walk END active=1 ready=1"]
        body="\n".join(lines)
        self.assertEqual(len(Sites.accepted(body)),2)
        for old,new in (("Stack","Arch"),("1901","0001"),("1901","6001"),("1901","1905"),
                        ("12345678","88888888"),("840","1500"),("14000,0","1,13040"),("END","quit")):
            with self.assertRaises(ValueError):
                Sites.accepted(body.replace(old,new,1))

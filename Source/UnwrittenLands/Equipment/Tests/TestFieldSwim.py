"""Parser rejection tests only. No game or image evidence."""
import unittest
from CheckFieldSwim import readings


class Swim(unittest.TestCase):
    def fixture(self):
        def row(i):
            old=200+i
            return ("FIELD_SUBJECT species=Stream trout id=72 retained=1 cm=200\n"
                    f"FIELD_SWIM_DEPTH id=72 frame={i} mm=200.0 iris=1.800 measured={old} "
                    f"presented={old+1} lens={old+1} override=1 post={old+1}\n")
        log="GENESIS_ISLAND digest=84a44bd3\nFIELD_PAN id=72\nWILDS_PATH kind=4 id=72 time=1\n"
        for n in range(3):
            log+=f"FIELD_SWIM begin={n}\n"
            log+="".join(row(i) for i in range(n*50+1,n*50+50))
            log+=f'Tracing Screenshot "ScreenShot{2*n}" taken with size:\n'
            log+=f"FIELD_SWIM shutter={n}\nFIELD_INPUT +LeftMouseButton\n"+row(n*50+50)
            log+="FIELD_PRESENTED id=72 u=0.04 v=-0.01\n"
            log+=f"FIELD_LENS mm=200.0 horizontal=10.29 focusCm={251+50*n} f=1.80 bias=0.00 kelvin=0\n"
            log+="GENESIS_PHOTO position=pool\n"
            log+=f'Tracing Screenshot "ScreenShot{2*n+1}" taken with size:\n'
            log+="FIELD_HIST pixels=100 saturated=0 peak=15\nFIELD_PRINT ok=1\n"
        return log+"FIELD_RESTORED swim\nFIELD_WALK distance=88\nFIELD_SWIM complete\nFIELD_WALK PASS\n"

    def test_depth(self):
        log=self.fixture()
        self.assertEqual(len(list(readings(log))),3)
        for old,new in (("frame=2 ","frame=1 "),("id=72 frame","id=73 frame"),("trout","gull"),
                        ("retained=1","retained=0"),("override=1","override=0"),("post=202","post=201"),
                        ("focusCm=251","focusCm=250"),("FIELD_PRESENTED id=72","FIELD_PRESENTED id=3"),
                        ("kind=4","kind=0"),("FIELD_INPUT","MISSING"),("ScreenShot0","../ScreenShot0"),
                        ("FIELD_SWIM_DEPTH id=72 frame=50 ","STALE "),("WALK PASS","WALK FAIL")):
            with self.subTest(old=old),self.assertRaises((AssertionError,ValueError)):
                list(readings(log.replace(old,new,1)))
        # An otherwise strong finder cannot mask one missed photograph.
        with self.assertRaisesRegex(AssertionError,"shutter focus regressed"):
            list(readings(log.replace("presented=251 ","presented=250 ")))
        with self.assertRaisesRegex(AssertionError,"no shutter demonstrated"):
            for depth in (251,301,351):
                log=log.replace(f"lens={depth} override=1 post={depth}",f"lens={depth-1} override=1 post={depth-1}")
                log=log.replace(f"focusCm={depth} ",f"focusCm={depth-1} ")
            list(readings(log))
        with self.assertRaises(AssertionError):
            list(readings(log.replace("presented=","presented=1")))  # out of range

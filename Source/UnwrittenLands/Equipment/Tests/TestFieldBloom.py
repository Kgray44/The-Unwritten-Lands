"""Exercise only the checker with synthetic logs, never as camera evidence."""
import unittest
from CheckFieldBloom import readings


class TestBloom(unittest.TestCase):
    def test_sequence(self):
        log=""
        for i,label in enumerate(("wide","bloom","behind","return")):
            manual=i==2
            log+=f"FIELD_BLOOM cm=174.0 surface=225.0 manual={int(manual)}\n"
            log+=f"FIELD_STEM {label} expectedCm=174.0\n"
            log+=f'Tracing Screenshot "ScreenShot{2*i:05}" taken with size: 1024 x 768\n'
            log+=f"FIELD_STEM_SHUTTER cm=174.0 manual={int(manual)}\n"
            log+=f"FIELD_LENS mm={125 if i else 50} horizontal={16.39 if i else 39.60} "
            log+=f"focusCm={243.6 if manual else 174.0} f=4.00 bias=0.00 kelvin=0\n"
            log+="GENESIS_PHOTO position=bank fov=16.39\n"
            log+=f'Tracing Screenshot "ScreenShot{2*i+1:05}" taken with size: 1024 x 768\n'
            log+="FIELD_HIST pixels=786432 saturated=0 peak=65010\nFIELD_PRINT ok=1\n"
        log+="FIELD_RESTORED bloom\nFIELD_WALK distance=100\nFIELD_STEM PASS\nFIELD_WALK PASS\n"
        self.assertEqual(len(list(readings(log))),4)
        for old,new in (("manual=1","manual=0"),("surface=225","surface=138"),("mm=125","mm=165"),
                        ("243.6","174.0"),("cm=174.0","cm=175.0"),("position=bank","position=valley"),
                        ("SHUTTER cm=174","SHUTTER cm=0"),("STEM return","STEM wide"),("ok=1","ok=0"),("WALK PASS","WALK FAIL")):
            with self.subTest(old=old), self.assertRaises((ValueError,AssertionError)):
                list(readings(log.replace(old,new,1)))

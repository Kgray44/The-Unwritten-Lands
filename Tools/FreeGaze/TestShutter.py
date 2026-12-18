"""Hold evidence from a synthetic two-player route, no private data or photo required."""
import unittest
from Shutter import audit


class HoldTest(unittest.TestCase):
    setup = ("LogInit: Command Line: -FieldCamera -FreeGaze -CompanionTest -FieldEdges -multihome=127.0.0.1\n"
             "GENESIS_JOIN matched revision=1 digest=aaaaaaaa\n")
    leg = ("FIELD_PAIR local=4 remote=4 fov=39.60 observer=90.00\n"
           "[ 12]LogTemp: Display: FIELD_EDGE LeftMouseButton press=1 release=0 down=1 prior=0 goal=2\n"
           "[ 13]LogTemp: Display: FIELD_EDGE LeftMouseButton press=0 release=1 down=0 prior=0 goal=2\n"
           "FIELD_LATENCY ticket=3 mode=1 frames=2 viewing=1\n"
           "[ 14]LogTemp: Display: FIELD_PRINT ok=1 size=640x482 throughVerificationMs=99.9\n"
           "FIELD_AFTER_PRINT local=4 remote=4 fov=39.60 observer=90.00\n"
           "FIELD_EDGE C press=1 release=0 down=1 prior=0 goal=2\n")
    end = "FIELD_PAIR PASS\nLog file closed,\n"

    def states(self, first, second):
        return [r[1] for r in audit(self.setup+first.replace("mode=1","mode=3")+
                                    second.replace("mode=1","mode=2")+self.end)]

    def test_both(self):
        self.assertEqual(self.states(self.leg,self.leg),["PASS","PASS"])

    def test_host_first_and_order(self):
        setup = self.setup.replace("-FieldEdges","-FieldEdges -FieldHostFirst")
        host = self.leg.replace("mode=1","mode=2")
        peer = self.leg.replace("mode=1","mode=3")
        self.assertEqual([r[:2] for r in audit(setup+host+peer+self.end)],
                         [("host","PASS"),("peer","PASS")])
        for wrong in (self.setup+host+peer,setup+peer+host,setup+host+host):
            with self.assertRaises(ValueError):
                audit(wrong+self.end)

    def test_old_pass_does_not_imply_hold(self):
        old = "".join(line for line in self.leg.splitlines(True) if "FIELD_AFTER_PRINT" not in line)
        lost = old.replace("down=0 prior=0 goal=2","down=0 prior=0 goal=1")
        self.assertEqual(self.states(old,lost),["NOT RUN","FAIL"])

    def test_incomplete_or_stale(self):
        for a,b in (("viewing=1","viewing=0"),("AFTER_PRINT local=4","AFTER_PRINT local=2"),
                    ("FIELD_LATENCY","FIELD_CUT frame=13\nFIELD_LATENCY"),
                    ("FIELD_AFTER_PRINT","FIELD_RELEASE reason=revoked\nFIELD_AFTER_PRINT")):
            with self.subTest(a=a):
                self.assertEqual(self.states(self.leg.replace(a,b),self.leg),["FAIL","PASS"])
        with self.assertRaises(ValueError):
            self.states(self.leg,self.leg.replace("FIELD_PRINT ok=1","FIELD_PRINT ok=0"))


if __name__=="__main__":
    unittest.main()

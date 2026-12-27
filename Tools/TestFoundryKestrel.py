"""Pure receipt tests; no native execution or lease."""
import unittest
from FoundryKestrel import CAPABILITIES, outcome, supports

ARM="LIVING_THIN_OBSTACLE_ARM actual=1 thickness_cm=2.0 point=V(X=0,Y=0,Z=0) speed_ms=3.780"
CONTACT="KESTREL_WING_CONTACT sweep panel=3 actor=LivingAirThinObstacle component=Box_1 open=1.000 impact=V(X=0,Y=0,Z=0)"
RESPONSE="LIVING_THIN_OBSTACLE_RESPONSE folded=1 elapsed_s=0.218"
END="KESTREL_NATIVE_PROBE PASS isolated thin wing-obstacle response max_lift=937.46"
EXIT="LogExit: Exiting."
LOG="\n".join((ARM,CONTACT,RESPONSE,END,EXIT))

class IsolatedKestrel(unittest.TestCase):
    def test_exact_capability(self):
        self.assertTrue(supports("\n".join(CAPABILITIES)))
        self.assertFalse(supports("\n".join(CAPABILITIES[1:])))
    def test_complete_markers_only(self):
        result=outcome(LOG,123,0)
        self.assertEqual(result["outcome"],"pass")
        self.assertFalse(result["persistence"])
        self.assertFalse(result["dry_landing"])
        self.assertFalse(result["flight_feel"])
        for bad in (LOG.replace(CONTACT,""),LOG.replace(CONTACT,CONTACT.replace("LivingAirThinObstacle","Island_0")),
                    LOG.replace(RESPONSE,RESPONSE.replace("0.218","3.1")),LOG.replace(EXIT,""),
                    LOG.replace(CONTACT,CONTACT.replace("1.000","0.500")),LOG+"\n"+CONTACT,
                    LOG.replace(END,"KESTREL_NATIVE_PROBE PASS unrelated max_lift=3"),
                    LOG.replace(ARM,ARM.replace("3.780","...")),LOG+"\nEnsure condition failed"):
            self.assertEqual(outcome(bad,123,0)["outcome"],"fail")
        self.assertEqual(outcome(LOG,123,1)["outcome"],"fail")
        self.assertEqual(outcome(LOG,None,0)["outcome"],"fail")
    def test_core_review_negative_cases(self):
        # Actual Core review 3fc509... found these three false positives.
        for bad in ("\n".join((EXIT,ARM,CONTACT,RESPONSE,END)),
                    LOG.replace(END,"KESTREL_NATIVE_PROBE FAIL malformed\n"+END),
                    LOG.replace(CONTACT,CONTACT.replace("1.000","2.000"))):
            self.assertEqual(outcome(bad,123,0)["outcome"],"fail")
    def test_reject_ambiguous_sequence_or_measurement(self):
        for bad in (LOG+"\n"+EXIT,LOG.replace(EXIT,EXIT+"\n"+END),LOG.replace(EXIT,EXIT+" "+EXIT),
                    LOG.replace(ARM,ARM+"\nLIVING_THIN_OBSTACLE_ARM malformed"),
                    LOG.replace(CONTACT,CONTACT+"\nKESTREL_WING_CONTACT malformed"),
                    LOG.replace(RESPONSE,RESPONSE+"\nLIVING_THIN_OBSTACLE_RESPONSE malformed"),
                    LOG.replace(CONTACT,CONTACT.replace("panel=3","panel=7")),
                    LOG.replace(ARM,ARM.replace("3.780","9"*400)),
                    LOG.replace(END,END.replace("937.46","9"*400)),
                    LOG.replace(EXIT,"LogExit: Exiting malformed"),
                    LOG.replace(END,END+"\nKESTREL_NATIVE_PROBE FAIL malformed")):
            self.assertEqual(outcome(bad,123,0)["outcome"],"fail",bad[:100])
    def test_exact_process_metadata(self):
        # Core receipt 88f88eea...: bool and negative PID formerly passed.
        for pid in (True,False,-1,0,1.0,"123",None):
            self.assertEqual(outcome(LOG,pid,0)["outcome"],"fail")
        for code in (True,False,0.0,"0",None):
            self.assertEqual(outcome(LOG,123,code)["outcome"],"fail")
        for pid in (True,False,-1,0,1.0,"123"):
            self.assertEqual(outcome(LOG,pid,75)["outcome"],"fail")
        self.assertEqual(outcome(LOG,123,0)["outcome"],"pass")
        self.assertEqual(outcome("",None,75)["outcome"],"blocked")
        self.assertEqual(outcome(LOG,123,75)["outcome"],"interrupted")
    def test_yield_and_native_fail(self):
        self.assertEqual(outcome(LOG,123,75)["outcome"],"interrupted")
        self.assertEqual(outcome(LOG,123,124)["outcome"],"interrupted")
        self.assertEqual(outcome("",None,75)["outcome"],"blocked")
        hold=outcome("KESTREL_NATIVE_PROBE FAIL thin obstacle did not trigger swept wing clearance max_lift=2.0\n"+EXIT,123,0)
        self.assertEqual(hold["outcome"],"fail")
        self.assertIn("did not trigger",hold["failure"])
if __name__=="__main__":unittest.main()

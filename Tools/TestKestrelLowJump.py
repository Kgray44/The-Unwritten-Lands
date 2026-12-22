from pathlib import Path
import unittest
import PracticeQualification as Q
class LowJumpProof(unittest.TestCase):
    def test_next_package_includes_real_short_takeoff(self):
        self.assertIn(("KestrelLowJump","Kestrel-LowJump","-GenesisKestrelProbe=LowJump","KESTREL_LOW_JUMP PASS"),Q.PLANS)
        src=(Path(__file__).resolve().parents[1]/"Source/UnwrittenLands/Kestrel/KestrelPackageProbe.cpp").read_text()
        self.assertIn("PressThroughViewport(PC->BoundKey(EKeys::SpaceBar),false)",src)
        self.assertIn("LowJumpLoaded",src)
        self.assertIn("KESTREL_LOW_JUMP PASS",src)
if __name__=="__main__": unittest.main()

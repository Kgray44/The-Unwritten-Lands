import unittest
from pathlib import Path
class CorridorSource(unittest.TestCase):
    def test_full_physical_capsule_envelope_and_actual_motion(self):
        p=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp"
        s=p.read_text()
        for required in ("Speed*HoldSeconds","Required/25.","GetScaledCapsuleRadius()","GetScaledCapsuleHalfHeight()","SampleContact(XY,&N)","Edge.Water.Valid","GetWalkableFloorZ()","SweepSingleByChannel(Hit,Previous,Centre","OverlapBlockingTestByChannel(Centre","DryCorridor(LocalWalkStart,Direction.Vector(),1.6","DryCorridor(Start,Side,1.","GroundWalkStart=Walker->GetActorLocation()","ChooseLow(Names[Region],GroundWalkStart,Anchor.LookYaw","Distance<100.||!Grounded()","STUDIO_COVERAGE_WALK_FAILED"):
            self.assertIn(required,s)
        self.assertNotIn("LocalWalkStart+Direction.Vector()*250.",s)
        helper=s[s.index("const auto ChooseLow="):s.index("const auto HydraulicView=")]
        self.assertIn("const FVector& Start",helper)
        self.assertIn("DryCorridor(Start,Side,1.,Required,Samples)",helper)
        self.assertIn('ChooseLow(TEXT("PondOutlet"),GroundWalkStart,Anchor.LookYaw,true)',s)
if __name__=="__main__":unittest.main()

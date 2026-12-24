"""Source-only contract for after-movement carrier reconciliation, no native claim."""
from pathlib import Path
import unittest
root=Path(__file__).resolve().parents[2]
k=root/"Source"/"UnwrittenLands"/"Kestrel"
read=lambda p:(k/p).read_text(encoding="utf8")
class Transport(unittest.TestCase):
    def test_after_native_movement_and_clearance(self):
        s=read("KestrelPractice.cpp")
        a=s.index("void UKestrelPractice::OnGliderMovementUpdated")
        b=s.index("void UKestrelPractice::Fold",a)
        hook=s[a:b]
        for token in ("EndFlightVolume()","Movement->IsFalling()","Kestrel::Phase::Loaded","Movement->Velocity","P(OldVelocity*.01)","TransportNativeCourse","ClearWing(&Transport.Wing,State.Equipment.Open,0.)","KESTREL_NATIVE_COURSE_TRANSPORT","State.Wing=Transport.Wing","PosePilot(Kestrel::Carrier(State.Wing"):
            self.assertIn(token,hook)
        self.assertLess(hook.index("ClearWing(&Transport.Wing"),hook.index("State.Wing=Transport.Wing"))
        self.assertNotIn("Movement->Velocity=",hook)
        self.assertNotIn("AddForce(",hook)
        self.assertNotIn("SetActorLocation",hook)
        self.assertIn("bCourseTransportBlocked=true",hook)
        self.assertIn("OnComponentHit.AddUniqueDynamic",s)
        self.assertIn("OnComponentHit.RemoveDynamic",s)
        self.assertNotIn("SetNotifyRigidBodyCollision",s)
    def test_real_rendered_probe_not_weakened(self):
        s=read("KestrelPackageProbe.cpp")
        self.assertIn("LoadedSeconds>1.4&&V.Size2D()>300.",s)
        self.assertIn("ReadRenderedFlightHeadingDegrees(RenderedYaw)",s)
        self.assertIn("FMath::Max(StateError,RenderedError)",s)
        self.assertIn("GroundYawSamples<10||MaxGroundYawError>12.5",s)
        self.assertIn("if(!CollisionProbe&&Practice->CourseTransportBlocked())return End(false",s)
        self.assertIn("WingMesh->GetForwardVector()",read("KestrelPractice.cpp"))
    def test_no_rewrite_ordinary_course_or_launch(self):
        s=read("NativeCourseTransport.h")
        for token in ("LaunchYawFollow(FlightAge)<1.","R.BeforeSpeed<5.||R.AfterSpeed<3.","R.AfterSpeed>R.BeforeSpeed*.65","R.Wing.Yaw=Wrap(Wing.Yaw+R.DeltaYaw)","R.ResultError=Wrap(R.Wing.Yaw-NewYaw)"):
            self.assertIn(token,s)
        self.assertNotIn("R.Wing.Pitch=",s);self.assertNotIn("R.Wing.Bank=",s)
if __name__=="__main__":unittest.main()

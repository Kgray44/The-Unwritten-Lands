from pathlib import Path
import unittest

ROOT=Path(__file__).resolve().parents[2]
class StudioShoreSource(unittest.TestCase):
    def test_actual_owner_not_legacy_circle(self):
        shore=(ROOT/'Source/UnwrittenLands/Shore.cpp').read_text(encoding='utf-8-sig')
        world=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text(encoding='utf-8-sig')
        water=(ROOT/'Source/UnwrittenLands/Water.cpp').read_text(encoding='utf-8-sig')
        self.assertIn('if(StudioWorld)return StudioGround(WorldPosition,Height,Contact,FloorNormal);',water)
        self.assertIn('!Query(*StudioRun,Local.X*.01,Local.Y*.01,P)',world)
        self.assertIn('SampleGround(Point,GroundHeight,Time,&Contact)',shore)
        self.assertIn('if (StudioWorld && StudioState.Safe())',shore)
        self.assertIn('if (!StudioWorld && Within && Feet>-WadeLimit)',shore)
        self.assertIn('const bool Within=Relative.Size2D()<Recipe.Radius*98.;',shore)
        self.assertIn('Floor.IsWalkableFloor()&&Floor.HitResult.GetComponent()==Surface',shore)
        self.assertIn('Floor.HitResult.ImpactNormal.Z>.84)',shore)
        self.assertIn('Dry.Safe()&&!Dry.Wet&&FMath::Abs(Hit.ImpactPoint.Z-Dry.FloorZ)<=3.',shore)
        self.assertIn('if (Landing(Safe,i)) Restored=Walker->TeleportTo(Safe,Walker->GetActorRotation());',shore)
        self.assertIn('STUDIO_SHORE_RETURN',shore)
    def test_diagnostic_seat_neighborhood(self):
        ui=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text(encoding='utf-8-sig')
        self.assertIn('actual seat left requested terrain neighborhood',ui)
        self.assertIn('settled seat left requested terrain neighborhood',ui)
        self.assertEqual(ui.count('Anchor.LocalM)>3.3*3.3'),1)
        self.assertEqual(ui.count('Anchor.LocalM)>FMath::Square(Region==3&&FParse::Param(Args,TEXT("StudioRockShelfSiteWitness"))?.10:3.3)'),2)
        self.assertEqual(ui.count('!HydraulicSeatStillNearby()'),2)
        self.assertIn('return FVector2D::DistSquared(FVector2D(ActualLocal.X,ActualLocal.Y),Anchor.LocalM)<=3.3*3.3;',ui)
if __name__=='__main__': unittest.main()

import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class RockShelfSeatReview(unittest.TestCase):
    def test_exact_existing_seat_and_unbiased_bounded_order(self):
        world=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
        ui=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
        self.assertIn('Candidates.Sort([](const FScored& A,const FScored& B){return A.Rank>B.Rank;});',world)
        self.assertIn('FMath::Min(48,Candidates.Num())',world)
        self.assertIn('if(Kind==4&&FParse::Param(FCommandLine::Get(),TEXT("StudioRockShelfSiteWitness")))',world)
        self.assertIn('if(!StudioCoverageSeat(Candidate.LocalM,nullptr,Seat))',world)
        self.assertIn('admitted=0 reason=existing_actual_seat_rejected',world)
        self.assertIn('admitted=1 actual_seat_m=',world)
        self.assertIn('if(!Q.Valid||Q.Wet||Q.NormalZ<.85)continue;',world)
        self.assertIn('FMath::Abs(Hit.ImpactPoint.Z-Center.Z)>3.',world)
        self.assertIn('FCollisionShape::MakeCapsule(44.f,100.f)',world)
        self.assertIn('for(double R:{0.,.8,1.6,2.4,3.2})',world)
        self.assertIn('STUDIO_ROCK_SHELF_ROUTE_NOMINAL scene=',ui)
        self.assertIn('if(!Site->StudioCoverageSeat(Anchor.LocalM,Walker,Seat))return Fail',ui)
        self.assertIn('double Raise=0.;std::size_t Face=0;',world)
if __name__=="__main__":unittest.main()

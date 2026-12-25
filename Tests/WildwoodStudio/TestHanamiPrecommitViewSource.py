from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
class PrecommitView(unittest.TestCase):
 def test_actual_first_person_owner_retry_without_toggle_back(self):
  n=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
  region=n.split('if(FParse::Param(Args,TEXT("StudioMixedForestWalk"))')[1].split('FString Why;if(!Grounded()')[0]
  for x in ('InitialFirstPerson=PC->ProvinceFirstPerson()','SetStage(1,120.)','ActualGround&&PawnView&&PC->IsLocalController()&&!PC->ProvinceFirstPerson()&&Now>=ViewRetryAt','ViewRetryAt=Now+.5;PC->ToggleView()','ActualFirst=PC->FirstPersonWalk()','ActualGround&&ActualFirst&&Settled()','!ActualGround||!ActualFirst||!ActualSettled||!Resident','STUDIO_MIXED_WALK_READY','STUDIO_MIXED_WALK_TIMEOUT','initial_relocations=1 post_commit_relocations=0'): self.assertIn(x,region)
  self.assertEqual(region.count('Walker->TeleportTo('),1)
  self.assertIn('ViewChanged&&PC->ProvinceFirstPerson()!=InitialFirstPerson',region)
 def test_actual_stage_diagnostic_reports_ground_view_residency(self):
  n=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
  for x in ('movement_mode=%d contact_valid=%d contact_water=%d','pawn_view=%d settled=%d stable=%d resident=%d near=%d far=%d','GetWorld()->GetDeltaSeconds()','StudioCoverageResident(Position,ActualNear,ActualFar,true)'):self.assertIn(x,n)
if __name__=='__main__':unittest.main()

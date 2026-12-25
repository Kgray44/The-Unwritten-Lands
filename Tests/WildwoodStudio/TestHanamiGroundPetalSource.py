from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class HanamiGroundPetalNative(unittest.TestCase):
 def test_finite_real_source_no_fake_detachment(self):
  p=(ROOT/'Verdant/Zephyr/HanamiGroundDeposit.h').read_text()
  for x in ('InitialSeasonReserve=4096','TileVisualCap=2048','C.ActualRegistered','std::floor(X/SignedTileM)!=TX','H.Wet||H.Channel','H.RockPotential>.75','H.Moisture','H.Exposure'):self.assertIn(x,p)
  self.assertNotIn('Grass',p)
 def test_actual_registered_mesh_native_gate_and_scene_bounded_work(self):
  p=(ROOT/'WildwoodStudio/StudioHanamiPetalGroundNative.h').read_text()
  for x in ('HanamiPetalsPrivate::ApprovedSurfaceSources','HanamiPetalsPrivate::ExpectedBlend','StudioHanamiPetalReceipt.json','ContentSHA1','SM_YoshinoLoosePetal_06','SM_YoshinoLoosePetal_12','SM_YoshinoLoosePetal_16','Mat->IsTwoSided()','Collider->Bounds.GetBox()','GetSkinnedAsset()->GetPathName()','constexpr unsigned PerFrame=64','Surface.LineTraceComponent','Batch->IsRegistered()','Batch->bEvaluateWorldPositionOffset','actual_registered=1 actual_terrain_support=1 airborne=0 harvestable=0'):self.assertIn(x,p)
 def test_existing_ground_life_is_only_owner(self):
  p=(ROOT/'WildwoodStudio/StudioGroundLifeNative.h').read_text()
  for x in ('FInitialGroundOwner HanamiPetals','HanamiPetals.Begin()','HanamiPetals.Tick(Island,Surface,Near,*Structural','HanamiPetals.Retire(Key)','HanamiPetals.End()'):self.assertIn(x,p)
  w=(ROOT/'WildwoodStudio/StudioWorld.cpp').read_text()
  for x in ('HanamiPetals.ReadyAt','STUDIO_HANAMI_PETAL_STATION','airborne=0 optical_pending=1'):self.assertIn(x,w)
  route=(ROOT/'WildwoodStudio/StudioRoute.h').read_text();self.assertIn('StudioHanamiPetalGroundTrial',route)
if __name__=='__main__':unittest.main()

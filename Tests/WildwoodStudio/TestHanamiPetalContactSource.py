"""Source checks for owner/pool and real native petal seating; no native claims."""
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
class Contact(unittest.TestCase):
 def test_real_sole_and_pool(self):
  s=(ROOT/"WildwoodStudio/StudioGroundLifeNative.h").read_text()
  self.assertLess(s.index("Motion->Contacts>LastSerial"),s.index("HanamiPetals.ContactSeat"))
  self.assertLess(s.index("Movement->CurrentFloor.HitResult.GetComponent()!=&Surface"),s.index("HanamiPetals.ContactSeat"))
  self.assertIn("Rain=Island.RainAt(Hit.ImpactPoint,Now)",s)
  self.assertIn("GroundLife::LitterDamp(Site.Moisture,Wet,Rain)",s)
  self.assertEqual(s.count("Contact.Plant("),1)
  u=(ROOT/"Verdant/Zephyr/GroundContactUE.h").read_text()
  self.assertIn("GroundContact::MaxMoving",u);self.assertIn("GroundContact::MaxPerPlant",u)
  self.assertIn("GroundContact::PetalPlan",u);self.assertIn("PetalSettled(G,E.Index)",u)
 def test_native_seat_and_reentry(self):
  s=(ROOT/"WildwoodStudio/StudioHanamiPetalGroundNative.h").read_text()
  self.assertIn("Hit.GetComponent()!=&Surface",s)
  self.assertIn("!Site.Valid||Site.Wet||Site.Channel||!FMath::IsFinite(Site.HeightM)",s)
  self.assertIn("Site.WaterDepthM<0.||Site.WaterDepthM>.001",s)
  self.assertNotIn("Site.Pond",s)
  self.assertIn("OverlapBlockingTestByChannel",s)
  self.assertIn("GroupIds.Add(Batch,MoveTemp(Pending->Ids[I]))",s)
  self.assertIn("Settled.Find(T.Id)",s);self.assertIn("MaxSettled=8192",s)
  self.assertIn("GroupIds.Remove(G);GroupTiles.Remove(G);Destroy(G)",s)
  self.assertIn("SetCollisionEnabled(ECollisionEnabled::NoCollision)",s)
  self.assertIn("STUDIO_HANAMI_PETAL_REENTRY",s)
if __name__=="__main__":unittest.main()

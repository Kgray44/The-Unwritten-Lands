from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
P=(R/"HanamiSpringCarpetPlan.h").read_text();C=(R/"HanamiCrownFallFloor.h").read_text();N=(R/"StudioHanamiSpringCarpetNative.h").read_text();G=(R/"StudioHanamiPetalGroundNative.h").read_text()
class PhysicalMantle(unittest.TestCase):
 def test_existing_caps_and_native_contacts(self):
  for x in ("GroupCap=320","TriangleCap=1200000","BackfillAttemptCap=96","LooseCap=3072","CanAdmitSeat"):self.assertIn(x,P)
  for x in ("Turn<4","!CanAdmitSeat","!Seat(Surface,Query","W.Actual!=W.SeatCount","W.Triangles!=W.SeatTriangles","W.Supports!=W.Components"):self.assertIn(x,N)
 def test_mask_uses_accepted_native_geo(self):
  self.assertIn("PhysicalMantle?SparseCrownTrace:MaximumTransfer",C)
  self.assertIn("DepositUndercoat::Build(tx,ty,nativeAccepted,sample,clear,cover,PhysicalMantle)",C)
  self.assertIn("MoveTemp(Pending->CarpetWork.Accepted)",G)
 def test_disposable_only(self):
  for x in ("PhysicalMantle&&(!WildwoodStudio::HanamiPreview02ArtCarpetBankScope()||!CarpetArt","HanamiPreview02GroupedScope()","HanamiPreview02CrownFallUndercoat()","!FApp::IsUnattended()"):self.assertIn(x,G)
if __name__=="__main__":unittest.main()

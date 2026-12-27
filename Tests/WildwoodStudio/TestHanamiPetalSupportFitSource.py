from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class PetalSupportFit(unittest.TestCase):
 def test_narrow_native_owner(self):
  n=(R/"StudioHanamiSpringCarpetNative.h").read_text(encoding="utf-8-sig")
  g=(R/"StudioHanamiPetalGroundNative.h").read_text(encoding="utf-8-sig")
  for key in ("FitPetalSupportPlane","SupportPlaneFit","Src->SupportCount","Gap>Src->GapCm||Bury>Src->BuryCm","FMath::Abs(Shift)>.20","LineTraceComponent"):
   self.assertIn(key,n)
  self.assertIn("Carpet.SupportPlaneFit=PhysicalMantle&&WildwoodStudio::HanamiPreview02ArtCarpetBankApronScope()",g)
  self.assertIn("Turn<4",n)
if __name__=="__main__":unittest.main()

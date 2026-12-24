from pathlib import Path
import re
import unittest
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
class MotorFolioSource(unittest.TestCase):
 def setUp(self):
  self.s=(ROOT/"UI/CompassMotorSpecimen.cpp").read_text(encoding="utf8")
 def test_actual_readings_and_unchanged_controller_route(self):
  for label in ("Open free","Open brake","Open reversed","Toggle crank","Toggle contact","Step 1/120 s","Step 0.1 s","Step 1 s","Discard & reset specimen","Discard & close specimen"):
   self.assertEqual(self.s.count('Button(TEXT("'+label+'")'),1)
  for token in ("Fixture.Latest()","Fixture.CurrentSpecimen()","Fixture.Advance(Count)","Fixture.Reset(true)","Fixture.Close(true)","IsFocusable(true)","AccessibleText(Name)","EVisibility::HitTestInvisible","No specimen. Open one explicitly to begin.","Tick %llu | %.3f s | Contact %s%s"):
   self.assertIn(token,self.s)
  self.assertNotIn('GetDefaultFontStyle(TEXT("Regular"),FMath::RoundToInt',self.s)
 def test_schematic_is_presentation_only(self):
  art=self.s.split("class SMotorInkPlate",1)[1].split("class SSpecimenActionInk",1)[0]
  for token in ("R->ContactClosed","R->ContactPending","R->ShaftRadS","R->HandRadS","R->MotorV","R->MotorA","R->InputJ","R->KineticJ","R->HeatJ","SpecimenKind::Brake","SpecimenKind::Reversed","SetCanTick(false)"):
   self.assertIn(token,art)
  for token in ("Advance(","GetWorld(","SpawnActor(","SetTimer(","R->WindingJ","R->LoadJ","FPlatformTime"):
   self.assertNotIn(token,art)
  self.assertIn("1.-double(K)",art)
  self.assertIn("if(R&&R->InputJ>1.e-8)",art)
  self.assertIn("V.X<390.f",art)
  self.assertIn("V.X>=650.f",art)
  # Slate's native MakeRequiredArgs supports only limited arity; the palette
  # is passed as one aggregate, not six required arguments.
  self.assertIn("FSpecimenPalette P)",art)
if __name__=="__main__":unittest.main()

from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
class ReferenceGrade(unittest.TestCase):
 def setUp(self):
  self.lens=(ROOT/"UI/WayfinderLens.cpp").read_text(encoding="utf8")
  self.study=(ROOT/"WildwoodStudio/StudioLightingStudy.cpp").read_text(encoding="utf8")
 def test_guarded_read_only_and_separate_key(self):
  bypass=self.study.split("bool PreserveReferenceGrade",1)[1].split("bool FStudioReferenceKey::Begin",1)[0]
  for token in ("#if WITH_EDITOR && UE_BUILD_DEVELOPMENT","StudioReferenceGrade","!WalkingLens","!IsInGameThread()","!PC.IsLocalController()","PC.GetViewTarget()!=PC.GetPawn()","!PrivateReadback(*PC.GetWorld())","preserved_incoming=1","return false;"):
   self.assertIn(token,bypass)
  self.assertNotIn("StudioReferenceKey",bypass)
  for token in ("ColorSaturation","ColorGamma","SetIntensity(","SetWorldRotation(","AutoExposureBias=","SetFog","SetWithCurrentPriority","SaveConfig("):
   self.assertNotIn(token,bypass)
 def test_exact_grade_bypass_and_owner_order(self):
  guard="if (Sun > 0.f && !WildwoodStudio::PreserveReferenceGrade(*PC,View,WalkingLens))"
  self.assertEqual(self.lens.count(guard),1)
  self.assertLess(self.lens.index("WalkingLens=!(Kit"),self.lens.index(guard))
  start=self.lens.index(guard); end=self.lens.index("static const bool Shoulder",start)
  block=self.lens[start:end]
  for token in ("View.PostProcessBlendWeight = 1.f","Grade.AutoExposureBias += Sun * Options.DaylightTenths * .1f",".60f,Sun",".67f,.73f,Sun",".15f,Sun"):
   self.assertIn(token,block)
  self.assertLess(end,self.lens.index("FieldVideo::Camera(Grade"))
  self.assertIn("STUDIO_LIGHT_GRADE",self.study)
  self.assertIn("STUDIO_LIGHT_CAMERA",self.study)
if __name__=="__main__":unittest.main()

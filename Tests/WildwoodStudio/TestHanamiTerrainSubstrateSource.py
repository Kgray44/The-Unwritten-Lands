from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]
class T(unittest.TestCase):
 def test_actual_scope_and_owner(self):
  w=(R/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
  self.assertIn('SubstrateRequested&&ContinuityArm!=3',w)
  self.assertIn('Contact.Valid&&!Contact.Wet&&!Contact.Channel&&!Contact.Pond&&Contact.WaterDepthM<=.001',w)
  self.assertIn('if(SubstrateArm==1)FarData=',w)
  self.assertIn('V.NZ<.62f||V.Rock>.90f',w)
  self.assertIn('STUDIO_HANAMI_SUBSTRATE_ROLE_HIST',w)
  self.assertIn('same_pbr=1 geometry_unchanged=1',w)
  n=(R/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
  self.assertIn('terrain_substrate_scope',n);self.assertIn('LandscapeSubstrate)&&Landscape!=HanamiPreview02::LandscapeArm::Candidate',n)
  self.assertIn('same_material=1 same_lighting=1 no_root_claim=1',n)
if __name__=='__main__':unittest.main()

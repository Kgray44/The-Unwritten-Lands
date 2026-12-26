from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class TestLODStudy(unittest.TestCase):
 def test_no_tier_activation(self):
  s=(R/"ForestArtNative.cpp").read_text()
  f=s[s.index("bool WildwoodStudio::HanamiOuterCanopyNative::AuditFallbackSources("):]
  self.assertIn("GetInstanceTransform",f)
  self.assertIn("GetResourceForRendering",f)
  self.assertIn("GetAllowCPUAccess()",f)
  self.assertIn("LODMaterialMap",f)
  self.assertIn("GetTransformProvider()",f)
  self.assertIn("GetForcedLOD()",f)
  self.assertIn("tier_change=0",f)
  self.assertNotIn("SetForceDisableNanite",f)
  self.assertNotIn("LoadObject",f)
  self.assertNotIn("AddInstances",f)
 def test_separate_typed_fixture(self):
  s=(R/"StudioHanamiPreview02Native.cpp").read_text()
  self.assertIn("Outer-PBR-LODStudy-r01",s)
  self.assertIn('Seen.Contains(TEXT("studiohanamioutercanopylodstudy"))!=OuterLODNamed',s)
  self.assertIn("ESearchCase::CaseSensitive)||OuterLODNamed",s)
if __name__=="__main__":unittest.main()

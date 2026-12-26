from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
C=(ROOT/"StudioHanamiPreview02Native.cpp").read_text()
W=(ROOT/"StudioWorld.cpp").read_text()
A=(ROOT/"StudioHanamiDetachedPetalsNative.cpp").read_text()
class CompleteScope(unittest.TestCase):
 def test_exact_named_profile_and_all_required_flags(self):
  for x in ("ArtOverhaul-CompleteMantle-r01","CompleteNamed||AssemblyControlNamed","(SoilMantleNamed||CompleteNamed)!=SoilMantleRequested","AssemblyRequested!=(AssemblyCandidateNamed||CompleteNamed)","DetachedFuller!=(DetachedFullerNamed||CompleteNamed)","ShoreRequested||SettledRequested!=CompleteNamed","CompleteNamed&&(!CompactArtProfile||!DetachedFuller||!SoilMantleRequested||!AssemblyRequested)","STUDIO_HANAMI_ART_COMPLETE"):
   self.assertIn(x,C)
  self.assertIn("ArtNamed&&ArtRequested&&DisposableFailFast&&CompositeCalibrated",C)
  self.assertIn('&&!SharedSwardFollow&&!CompactTravelProfile&&!CompactArtProfile)))return Reject(TEXT("landscape_geo_triage_scope"));',C)
  self.assertIn("owner=0 release=0",C)
 def test_physical_mesh_before_placement(self):
  self.assertLess(W.index("ShoreBankMorphology::Apply(Run.Mesh"), W.index("Run.Mesh.ClassifyHabitat(ReclassifyShore)"))
  self.assertLess(W.index("Run.Mesh.ClassifyHabitat(ReclassifyShore)"),W.index("WildwoodStudio::AdaptiveMesh AlternateHummockMesh;"))
  self.assertIn("if(!SoilMantle||!WildwoodStudio::ShoreBankMorphology::Apply",W)
 def test_fuller_air_has_no_raw_bypass(self):
  self.assertIn("FullerRequested()&&!HanamiPreview02ArtOverhaul()&&!FParse::Param",A)
  self.assertIn("if(!Requested())return !FullerRequested();",A)
if __name__=="__main__":unittest.main()
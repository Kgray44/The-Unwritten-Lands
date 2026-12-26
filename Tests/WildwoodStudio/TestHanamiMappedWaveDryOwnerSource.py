from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class T(unittest.TestCase):
 def test_typed_water_owner_never_activates_full_group(self):
  s=(R/'StudioWorld.cpp').read_text();a=(R/'StudioHanamiPreview02Native.cpp').read_text();h=(R/'StudioHanamiPreview02Native.h').read_text()
  self.assertIn('HanamiPreview02MappedWaveArm()!=0&&WildwoodStudio::HanamiPreview02LandscapeArm()==WildwoodStudio::HanamiPreview02::LandscapeArm::Candidate&&WildwoodStudio::HanamiPreview02Mask()==WildwoodStudio::HanamiPreview02::GroundGuildCandidate&&FApp::IsUnattended()',s)
  self.assertIn('(WildwoodStudio::HanamiPreview02GroupedScope()||MappedWaterDryOwner)',s)
  self.assertIn('!MappedWaterDryOwner||!DryValleyWitness||!Spec.ContinuousDryValley||WildwoodStudio::HanamiPreview02GroupedScope()',s)
  self.assertIn('HanamiPreview02MappedWaveArm()!=0)return false;',a)
  self.assertIn('ContinuousDryValley&&!LandscapeAsync',a)
  self.assertIn('if(!HanamiPreview02Scope()||!FApp::IsUnattended())return 0;',h)
  self.assertIn('return V==TEXT("gust")?1:V==TEXT("steady")?2:0;',h)
 def test_native_actual_geometry_water_gates(self):
  s=(R/'StudioWorld.cpp').read_text()
  self.assertIn('MappedWaterDryOwner&&Digest!=0x4b8e24dcu',s)
  self.assertIn('ValleyWaterIdentity!=TEXT("883973368DF7A46EC57C16D1F9A4AC8F87D69941")||HydraulicMesh.Vertices.size()!=38028||HydraulicMesh.Faces!=66511',s)
  self.assertIn('AddValleyWater(WV.X);AddValleyWater(WV.Y);AddValleyWater(WV.Z);AddValleyWater(WV.Depth);AddValleyWater(WV.NX);AddValleyWater(WV.NY);AddValleyWater(WV.NZ)',s)
  self.assertIn('for(const auto VFace:HydraulicMesh.SourceFaces)AddValleyWater(VFace)',s)
  self.assertIn('STUDIO_MAPPED_WAVE_DRY_OWNER geometry=%08x source_sha1=%s source_vertices=%llu source_faces=%u continuous_candidate=1 full_group=0 actual_owner=1 release=0',s)
  self.assertLess(s.index('STUDIO_MAPPED_WAVE_DRY_OWNER geometry='),s.index('BindHydraulicSections(*Sea'))
if __name__=='__main__':unittest.main()

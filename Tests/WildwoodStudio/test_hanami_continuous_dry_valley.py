from pathlib import Path
import unittest
BASE=Path(__file__).resolve().parents[2]
D=BASE/'Source/UnwrittenLands/WildwoodStudio'
class TerrainValley(unittest.TestCase):
 def test_default_explicit_distinct_fixture(self):
  terrain=(D/'StudioTerrain.h').read_text();n=(D/'StudioHanamiPreview02Native.cpp').read_text();w=(D/'StudioWorld.cpp').read_text()
  self.assertIn('ContinuousDryValley=false',terrain)
  self.assertIn('Requested!=Transformation||GroupMode!=TEXT("transformation")',n)
  self.assertIn('TEXT("-ContinuousDryValley-")',n);self.assertIn('HanamiPreview02GroupedScope()&&FApp::IsUnattended()',w)
 def test_real_mesh_wet_immutable(self):
  mesh=(D/'StudioAdaptiveMesh.h').read_text();a=(D/'StudioAdaptiveField.h').read_text()
  self.assertIn('Wet|=A.Channel||double(A.HeightM)<=double(A.WaterM)+.025',mesh)
  self.assertIn('if(Wet)for(unsigned J=0;J<3;++J)Protected[I[K+J]]=1',mesh)
  self.assertIn('Heights[K]=Protected[K]?A.HeightM:',mesh)
  self.assertIn('V[K].NX=float(N.X/L)',mesh)
  self.assertIn('StudioAdaptiveIntents(TopologyReference?*TopologyReference:Field,Width)',a)
  self.assertIn('New.ApplyContinuousDryValley',a)
 def test_actual_source_profile(self):
  s=(D/'StudioRosewaterLayout.h').read_text();self.assertIn('Smooth(0.,8.,(r-1.)*shoreM)',s);self.assertIn('Smooth(0.,14.,(r-1.06)*shoreM)',s)
  self.assertIn('H=MixValue(H,std::min(H,Valley),Reach)',s);self.assertIn('Historical.Kind!=WetKind::Dry',s);self.assertIn('UncutTerrain(L,ReferenceX,Y,true)',s)
if __name__=='__main__':unittest.main()

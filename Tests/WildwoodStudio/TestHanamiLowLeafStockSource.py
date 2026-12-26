from pathlib import Path
import unittest
class LowLeafSource(unittest.TestCase):
 def test_scope_and_source(self):
  root=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
  p=(root/"HanamiDenseLitter.h").read_text();n=(root/"StudioHanamiDenseLitterNative.h").read_text();a=(root/"StudioHanamiPreview02Native.cpp").read_text()
  self.assertIn("LowLeafStock&&!out.Items.empty()&&out.Items.size()<TileCap",p)
  self.assertIn("out.LowLeafAdded>=LowLeafCap",p)
  self.assertIn("out.LowLeafTriangles+triangles>LowLeafTriangleCap",p)
  self.assertIn("false,0.,0,true,true",p)
  self.assertIn("g->SetForceDisableNanite(true);g->bOverrideMinLOD=true;g->MinLOD=LowLeafLod",n)
  self.assertIn("g->GetForcedLodModel()==0",n)
  self.assertIn("LowLeafStock!=LowLeafCandidateNamed",a)
  self.assertIn("STUDIO_HANAMI_LOW_LEAF_TILE",n)
  self.assertIn("item.LowLeaf?0x80000000u:0u",n)
  self.assertIn("w.Native.LowCount>w.Source.LowLeafAdded",n)
if __name__=="__main__":unittest.main()

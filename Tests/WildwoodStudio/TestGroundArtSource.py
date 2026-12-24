import json,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];TOOLS=ROOT/"Tools/WildwoodStudio"
sys.path.insert(0,str(TOOLS))
from GroundArtSource import *
class GroundArt(unittest.TestCase):
 def test_exact_provider_geometry(self):
    cache=Path(r"D:\UnwrittenLands\StudioGroundArtCC0-20261224")
    if not cache.exists():self.skipTest("Private D-only native source cache absent")
    rows=validate(cache)
    self.assertEqual([(r["id"],len(r["meshes"])) for r in rows],[("dry_branches_medium_01",3),("grass_medium_02",5),("celandine_01",5)])
    self.assertEqual(sum(r["living"] for r in rows),2)
 def test_source_graph_contract(self):
    author=(TOOLS/"GroundArtNative.py").read_text(encoding="utf-8-sig")
    graph=(TOOLS/"GroundArtNativeGraph.py").read_text(encoding="utf-8-sig")
    for text in (author,graph):compile(text,"source","exec")
    self.assertIn("BLEND_OPAQUE",graph);self.assertNotIn("BLEND_MASKED",graph);self.assertNotIn("T_Alpha",graph)
    self.assertIn("r=0.",graph);self.assertIn('wind.set_editor_property("inputs",[])',graph)
    self.assertIn("primitive_data_index",graph);self.assertIn("native_bounds_expected_cm",author)
    self.assertIn('assert a["files"]==seal(root,sink)',author)
 def test_full_editor_section_and_graph_readback(self):
    author=(TOOLS/"GroundArtNative.py").read_text(encoding="utf-8-sig")
    graph=(TOOLS/"GroundArtNativeGraph.py").read_text(encoding="utf-8-sig")
    for term in ("STUDIO_GROUND_ART_FULL_EDITOR_SUBSYSTEM_ADMITTED","-ExecutePythonScript","get_num_sections(0)","get_lod_material_slot","actual[\"lod0_sections\"]==q[\"lod0_sections\"]"):
        self.assertIn(term,author)
    self.assertIn("len(names)==len(inp)==8",graph)
    self.assertIn("wired[\"WindVelocity\"]",graph)
 def test_source_seam_default_off(self):
    h=(ROOT/"Source/UnwrittenLands/WildwoodStudio/GroundArtCandidate.h").read_text(encoding="utf-8-sig")
    for x in ("PrivateExactTrial=false","NativeFreshGraph=false","All13PathsAndHashes=false","PerNearTileBudget=12","s.ExistingOverlap","!s.TraversalClear","s.WaterDepthM>.025"):self.assertIn(x,h)
if __name__=="__main__":unittest.main()

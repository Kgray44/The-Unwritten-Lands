import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class StudioHitWitnessTest(unittest.TestCase):
    def test_official_safe_modes_scope(self):
        s=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioLumenGeometryWitness.h").read_text()
        for word in ("Modes[]={0,6,14,5,12,13,0}","StudioLumenGeometryDiagnostics","FApp::IsUnattended",
                     "r.Lumen.HardwareRayTracing.LightingMode","r.Lumen.Visualize.HardwareRayTracing.HitLighting",
                     "ENQUEUE_RENDER_COMMAND","actual_render_mode","matched_camera_drift","Restore()","no_hit_lighting=1"):
            self.assertIn(word,s)
        self.assertEqual(s.count("Visual->Set("),2)
        self.assertNotIn("FlushRenderingCommands",s)
if __name__=="__main__":unittest.main()

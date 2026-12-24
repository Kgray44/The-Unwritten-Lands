import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
class NeedleAuditTest(unittest.TestCase):
    def test_separate_read_only_scope(self):
        s=(ROOT/"Tests/Verdant/Lantern/NativeNeedleRepresentation.py").read_text()
        self.assertIn("MEASURED_GATE_REJECTION",s);self.assertIn("original_instance_loaded\":False",s)
        for token in ("inspect_branch_representation","raw_override_blend","get_material_instance_static_switch_parameter_value",
                      "original_graph_loaded","identical_attribute_links"):self.assertIn(token,s)
        for token in ("save_loaded_asset","set_editor_property","inspect_branch_mask","duplicate_asset"):self.assertNotIn(token,s)
    def test_material_proof_survives_geometry_rejection(self):
        s=(ROOT/"Tests/Verdant/Lantern/NativeNeedleRepresentation.py").read_text()
        self.assertLess(s.index('material_file.open("x"'),s.index("inspect_branch_representation"))
        for token in ("MEASURED_SOURCE_GEOMETRY_PARTIAL","MEASURED_MATERIAL_ONLY","native_json_unavailable","representation_complete","MEASURED_SCOPE_REJECTION"):
            self.assertIn(token,s)
    def test_geometry_reads_real_proxy_separately_and_reports_missing(self):
        s=(ROOT/"Source/CanopyReview/Private/LanternNeedleRepresentation.cpp").read_text()
        for token in ("GetMeshDescription(0)","GetRayTracingProxySettings","FoliageOverOcclusionBias","Data->RayTracingProxy",
                      "cpu_buffers_unavailable","bUsingRenderingLODs","extra_occluding_samples","missing_source_samples",
                      "mean_bidirectional_first_hit_delta_cm","Source[0].Triangles!=113911","Source[1].Triangles!=130071",
                      "FinishCompilation(ExactMeshes)","mesh_compiling_on_entry","exact_mesh_compilation_unfinished",
                      "source_polygon_slot_unknown","actual_rt_proxy_buffers_unmeasured"):
            self.assertIn(token,s)
        for token in ("SetRayTracingProxySettings","PostEditChange","MarkPackageDirty","BakeMaterials","FinishAllCompilation"):self.assertNotIn(token,s)
if __name__=="__main__":unittest.main()

import copy,unittest
from pathlib import Path
from MatureRTQualityGate import evaluate
ROOT=Path(__file__).resolve().parents[3]
class QualityGateTest(unittest.TestCase):
    def fixture(self):
        def row(axis,role,extra,missing,mean,max_depth):
            source=100;shared=source-missing
            return dict(axis=axis,role=role,source_hits=source,candidate_hits=shared+extra,extra_occluding_samples=extra,
                        missing_source_samples=missing,shared_hits=shared,mean_bidirectional_first_hit_delta_cm=mean,
                        max_bidirectional_first_hit_delta_cm=max_depth)
        baseline={"measured":True,"triangles":2403,"rt_and_raster_same_cpu_buffers":True,
                  "rows":[row(a,k,12,20,50.,200.) for a in range(5) for k in ("bark","foliage","decoration","union")]}
        quality={"measured":True,"triangles":19500,"cpu_position_buffer_bytes":1000000,"cpu_index_buffer_bytes":234000,
                 "serialized_buffer_bytes":2000000,"serialized_offline_bvh_bytes":500000,
                 "rows":[row(a,k,4,6,20.,90.) for a in range(5) for k in ("bark","foliage","decoration","union")]}
        data={"representation_complete":True,"source_geometry_verified":True,"actual_source_ray_count":5120,
              "actual_instances":906,"expanded_source_triangles":34705751,"quality_exact_root_and_nanite_settings":True,
              "quality_same_raster_fallback":True,"quality_dedicated_proxy":True,"quality_requested":True,"quality_bias":0,
              "quality_builder_input_triangles":100000,"quality_fraction":.2,"rt_proxy_uses_render_lods":True,
              "rt_proxy_lods":[baseline],"quality_rt_proxy_lods":[quality]}
        config={"status":"CONFIGURED","foliage_bias":0,"requested_target_triangles":20000,"actual_builder_input_triangles":100000,"requested_fraction":.2}
        return data,config
    def test_improvement_is_geometry_only(self):
        d,c=self.fixture();g=evaluate(d,c,50.)
        self.assertTrue(g["qualified_geometry_only"]);self.assertFalse(g["rendered_lighting_qualified"])
        self.assertFalse(g["native_gpu_vram_qualified"]);self.assertFalse(g["actual_instanced_skeletal_rt_qualified"])
        self.assertFalse(g["release_eligible"])
    def test_decline_if_bias_stem_raster_or_bound_regresses(self):
        d,c=self.fixture()
        for field,value in (("quality_bias",.1),("quality_same_raster_fallback",False),("quality_dedicated_proxy",False)):
            q=copy.deepcopy(d);q[field]=value;self.assertFalse(evaluate(q,c,50.)["qualified_geometry_only"])
        q=copy.deepcopy(d);q["quality_rt_proxy_lods"][0]["triangles"]=40001
        self.assertFalse(evaluate(q,c,50.)["qualified_geometry_only"])
        q=copy.deepcopy(d);row=next(x for x in q["quality_rt_proxy_lods"][0]["rows"] if x["axis"]==4 and x["role"]=="bark")
        row.update(source_hits=100,candidate_hits=99,extra_occluding_samples=21,missing_source_samples=22,shared_hits=78)
        self.assertFalse(evaluate(q,c,50.)["qualified_geometry_only"])
    def test_missing_or_malformed_evidence_rejects(self):
        d,c=self.fixture();d["quality_rt_proxy_lods"][0]["rows"].pop()
        with self.assertRaises(ValueError):evaluate(d,c,50.)
        d,c=self.fixture();d["actual_source_ray_count"]=3072
        with self.assertRaises(ValueError):evaluate(d,c,50.)
    def test_source_only_bounded_candidate_path(self):
        s=(ROOT/"Source/CanopyReview/Private/LanternMatureAssemblyRepresentation.cpp").read_text()
        for word in ("QualityTarget=20000","QualityHardCap=40000","NumInputTriangles","FoliageOverOcclusionBias=0.f",
                     "SetRayTracingProxySettings(Settings)","Candidate->NotifyRayTracingProxySettingsChanged()",
                     "Original->GetNaniteSettings()==Candidate->GetNaniteSettings","SameRasterFallback",
                     "quality_dedicated_proxy","root_stem_axes","quality_proxy_over_hard_cap_or_missing"):
            self.assertIn(word,s)
        self.assertNotIn("Original->SetRayTracingProxySettings",s)
        self.assertNotIn("Original->MarkPackageDirty",s)
if __name__=="__main__":unittest.main()

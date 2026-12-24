import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
class MatureAuditTest(unittest.TestCase):
    def test_bounded_authentic_source(self):
        s=(ROOT/"Source/CanopyReview/Private/LanternMatureAssemblyRepresentation.cpp").read_text()
        for word in ("VerifyStaticAssembly(Source,Target,Parts)","ExpectedUnique=885116","ExpectedExpanded=34705751",
                     "Assembly.Nodes.Num()!=906","Grid=32","InverseTransformPosition","InverseTransformVector",
                     "MeshTrees[Node.Part]->Trace","Node.Remap[Role]","RayTracingProxy","rt_and_raster_same_cpu_buffers",
                     "extra_occluding_samples","missing_source_samples","mean_bidirectional_first_hit_delta_cm"):
            self.assertIn(word,s)
        # One separately named exact private author is now adjacent to the
        # original audit. InspectMatureTreeCore/read-only entry still cannot
        # mutate any geometry or start a global compilation.
        start=s.index("static FString InspectMatureTreeCore")
        for word in ("SetRayTracingProxySettings","MarkPackageDirty","PostEditChange","FinishAllCompilation"):
            self.assertNotIn(word,s[start:])
    def test_cpu_bvh_no_silent_missing_geometry(self):
        s=(ROOT/"Source/CanopyReview/Private/LanternCoverageBVH.h").read_text()
        for word in ("Input.size()>2'000'000","T.Role>=3","std::nth_element","if(Count+2>64)return false",
                     "T>=0&&T<=MaxT","std::abs(Det)<1e-14"):self.assertIn(word,s)
    def test_read_only_native_scope(self):
        s=(ROOT/"Tests/Verdant/Lantern/NativeMatureAssemblyRepresentation.py").read_text()
        for word in ("exact(path,digest)","source_packages","MEASURED_MATURE_PARTIAL","MEASURED_MATURE_REJECTION",
                     "actual_source_ray_count","inspect_mature_tree_representation"):
            self.assertIn(word,s)
        for word in ("save_loaded_asset","duplicate_asset","set_editor_property"):self.assertNotIn(word,s)
if __name__=="__main__":unittest.main()

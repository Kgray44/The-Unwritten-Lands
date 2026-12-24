import unittest
from WindBatchEvidence import inspect, LIMIT

def fixture():
    rows=[]
    for pid, stage in ((51,"Arrival"),(52,"Return")):
        rows.append(f"STUDIO_WIND_SHARED_PROVIDER begin provider_id={pid} world=W")
        for n in range(1,9):
            rows.append(f"STUDIO_WIND_ADMISSION path=/Game/Tree{n} asset_id={n} provider_id={pid} raw_bones=100 poses=8 transforms=1600 total_transforms={1600*n} total_hierarchy={100*n} total_object_space={1000*n} limit={LIMIT} sources={n} metadata_bones=100")
        for n in range(1,9):
            rows.append(f"STUDIO_WIND_BATCH stage={stage} path=/Game/Tree{n} batches=4 instances=9 provider_count=1 provider_id={pid} raw_bones=100 poses=8 missing=0")
            rows.append(f"STUDIO_NANITE_SOURCE stage={stage} path=/Game/Tree{n} batches=4 instances=9")
        rows.append(f"STUDIO_WIND_SHARED_PROVIDER end provider_id={pid} sources=8 transforms=12800")
    return "\n".join(rows)

class WindBatchEvidence(unittest.TestCase):
    def test_actual_identity_budget_and_stage(self):
        result=inspect(fixture(),["Arrival","Return"],2)
        self.assertEqual(result["lifetimes"][0]["transforms"],12800)
        self.assertFalse(result["optical_branch_motion_claim"])
    def test_mode0_mesh_bake_not_required(self):
        result=inspect(fixture().replace("metadata_bones=100","metadata_bones=0"),["Arrival","Return"],2)
        self.assertFalse(result["force_solver_qualified"])
        self.assertFalse(result["lifetimes"][0]["mesh_baked_metadata"]["/Game/Tree1"]["force_bake_count_matches"])
    def test_reject_real_renderer_overflow(self):
        for kind in ("Transform","Object-space","Bone hierarchy"):
            with self.assertRaises(ValueError):
                inspect(fixture()+f"\nLogSkinningSceneExtension: Error: {kind} skinning buffer reached max capacity; ref pose",["Arrival","Return"],2)
    def test_reject_duplicate_provider_or_wrong_gpu_count(self):
        for before,after in (("provider_count=1 provider_id=51","provider_count=2 provider_id=0"),("metadata_bones=100","metadata_bones=101"),("poses=8","poses=7"),("STUDIO_NANITE_SOURCE stage=Arrival path=/Game/Tree1 batches=4 instances=9","STUDIO_NANITE_SOURCE stage=Arrival path=/Game/Tree1 batches=4 instances=8")):
            with self.assertRaises(ValueError):
                inspect(fixture().replace(before,after,1),["Arrival","Return"],2)

if __name__=="__main__":
    unittest.main()

import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class OpenBladeRuntimeSource(unittest.TestCase):
    def setUp(self):
        self.s=(ROOT/'StudioBermudaTrialNative.cpp').read_text()
    def test_denied_until_exact_private_original(self):
        stub=(ROOT/'OpenBladeGapSources.h').read_text()
        self.assertIn('SealCount=0',stub)
        self.assertIn('StudioOpenBladeGapRuntimeAdmission.json',self.s)
        self.assertIn('OpenBladeGapApproved::SealCount!=11',self.s)
        self.assertIn('OpenBlades&&!BeginOpenBlades(Dir)',self.s)
        self.assertIn('OpenBlades&&(!FeatheredBeds||AlphaArm!=BermudaAlphaEdge::Arm::Ordinary',self.s)
        self.assertIn('WayfinderTest-Studio-Coverage-Bermuda-Micro-Organic-Feathered-OpenBlade-',self.s)
        self.assertIn('TEXT("StudioOpenBladeGap")',(ROOT/'StudioRoute.h').read_text())
    def test_native_baked_heel_and_real_root_contact(self):
        self.assertIn('T.AddToTranslation(-T.TransformVector(Heel))',self.s)
        self.assertIn('SetCustomPrimitiveDataFloat(20,float(Heel.Z))',self.s)
        self.assertIn('SetCustomPrimitiveDataFloat(22,float(Heel.X))',self.s)
        self.assertIn('GetCustomPrimitiveData().Data',self.s)
        self.assertIn('Readback.TransformPosition(Heel+FVector(P.X*100.',self.s)
        self.assertIn('FVector::Dist(Hit.ImpactPoint,Point)>.81',self.s)
        self.assertIn('actual_pose=1 actual_cpd=1 source_root_metadata=1 cpu_buffer_readback=0',self.s)
        self.assertIn('STUDIO_OPEN_BLADE_TRANSFORM',self.s)
    def test_mixed_root_index_and_independent_budget(self):
        self.assertIn('OpenPlanned.Add(Key,MoveTemp(G))',self.s)
        self.assertIn('actual_instance_transforms=1 metadata_from_fresh_source=1 root_separation_m=.008 across_resident_tiles=1',self.s)
        self.assertIn('if(!Index.Clears(Points))return false;Index.Add(Points);',self.s)
        self.assertIn('ActualIds!=ChosenIds||Actual.Units!=Used.Units',self.s)
        self.assertIn('RetireOpenBlades(Owner,A)',self.s)
        self.assertIn('OpenResident.GetKeys(OpenKeys)',self.s)
    def test_optical_metadata_is_not_cpu_buffer_claim(self):
        self.assertIn('ReadStudioOpenBladeOptical',self.s)
        self.assertIn('Selected->GetStaticMesh()->bAllowCPUAccess',self.s)
        self.assertIn('OpenBladeGapApproved::TipCm(Variant,I)',self.s)
        self.assertIn('Out.Pose.TransformPosition(Native)',self.s)
        self.assertIn('Out.Pose.TransformPosition(Tip)',self.s)
if __name__=='__main__':unittest.main()

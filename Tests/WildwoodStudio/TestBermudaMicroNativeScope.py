"""Source-only boundaries; no native/optical or density qualification."""
import unittest
from pathlib import Path
S=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class MicroNativeScope(unittest.TestCase):
    def setUp(self):
        self.cpp=(S/"StudioBermudaTrialNative.cpp").read_text()
    def test_explicit_disjoint_private_scope(self):
        self.assertIn('if(MicroPacking&&(MeasuredPacking||!FParse::Param',self.cpp)
        self.assertIn('WayfinderTest-Studio-Coverage-Bermuda-Micro-',self.cpp)
        self.assertIn('StudioBermudaMicroPacking', (S/"StudioRoute.h").read_text())
        self.assertIn('SealCount=0', (S/"BermudaMicroPatchSources.h").read_text())
    def test_private_union(self):
        for name in ("StudioGroundNative.cpp","StudioShrubOpticalNative.cpp"):
            text=(S/name).read_text()
            self.assertIn('TEXT("StudioBermudaMicroPacking")',text)
            self.assertIn('TEXT("StudioFernMotionBuffer=")',text)
        self.assertIn('TEXT("StudioFernMotionBuffer=")',self.cpp)
        self.assertIn('TEXT("StudioBermudaMicroPacking")',(S/"StudioSSSTrial.h").read_text())
        self.assertNotIn('TEXT("StudioBermudaMicroPacking")',(S/"StudioReviewedPreviewNative.cpp").read_text())
        self.assertNotIn('TEXT("StudioFernMotionBuffer")',(S/"StudioReviewedPreviewNative.cpp").read_text())
    def test_actual_render_buffer_membership_and_corner_ownership(self):
        self.assertIn('L.IndexBuffer.GetAllowCPUAccess()',self.cpp)
        self.assertIn('Ordinals[A]!=Ordinals[B]||Ordinals[A]!=Ordinals[C]',self.cpp)
        self.assertIn('Bottom[I]!=Seen[I]||CornerSeen[I]!=Seen[I]',self.cpp)
        self.assertIn('SM_BermudaMicroRootUV_CPU_%02u',self.cpp)
    def test_actual_registration_and_budget(self):
        self.assertIn('for(const auto& R:Roots)',self.cpp)
        self.assertIn('actual_bottom_rays=%u',self.cpp)
        self.assertIn('Actual.Units!=Used.Units||Actual.Roots!=Used.Roots||Actual.Triangles!=Used.Triangles',self.cpp)
        self.assertIn('MicroResident.GetKeys(Old)',self.cpp)
        self.assertIn('no_owner_mutation=1 optical_cover=0',self.cpp)
    def test_same_physical_owner(self):
        self.assertIn('MicroData,true,Sample,Light,Patch,ClearPatch,ClearRoot',self.cpp)
        self.assertIn('MicroPacking&&InterleaveGrass(P,Metrics,true)',self.cpp)
        self.assertIn('Scope(Owner,Dir)',self.cpp)
if __name__=="__main__": unittest.main()

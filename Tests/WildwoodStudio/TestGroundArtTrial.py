import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"Source/UnwrittenLands/WildwoodStudio"
class TestGroundArtTrial(unittest.TestCase):
    def test_empty_pin_default_disabled(self):
        h=(SRC/"GroundArtTrialSources.h").read_text(encoding="utf-8-sig")
        s=(SRC/"ForestArtNative.cpp").read_text(encoding="utf-8-sig")
        self.assertIn("ApprovedCount=0",h)
        self.assertIn('ReceiptSHA1[]=TEXT("")',h)
        for x in ("GroundArtTrial::ApprovedCount!=13","GroundArtTrial::SealCount<26", "GroundArtRequested()&&!GroundArtExactAdmission(Error)","FPaths::ProjectDir(),File","FSHA1::HashBuffer"):
            self.assertIn(x,s)
    def test_existing_art_budget_precedes_optional(self):
        h=(SRC/"ForestArt.h").read_text(encoding="utf-8-sig")
        self.assertLess(h.index("plan.Items.insert(plan.Items.end(),acceptedScree"),h.index("metrics->GroundArtTrial&&!farOnly"))
        self.assertIn("plan.Items.size()>=TileBudget",h)
        self.assertIn("GroundArtCandidate::PerNearTileBudget",h)
        self.assertIn("k>=Role::ShrubMiddle&&k<=Role::ScanRoot",h)
        self.assertIn("embed>.065",h)
        self.assertIn("branch?Contact::None:Contact::Rooted",h)
    def test_real_root_wpo_and_material(self):
        s=(SRC/"ForestArtNative.cpp").read_text(encoding="utf-8-sig")
        self.assertIn("CC0Living(Group.Kind)||GroundAccentLiving(Group.Kind)",s)
        self.assertIn("Mesh->GetNumTriangles(0)",s)
        self.assertIn("M->GetBlendMode()!=BLEND_Opaque",s)
        self.assertIn("Ground art unexpected source collision",s)
        self.assertIn("D[20]==float(Heel.Z)",s)
    def test_rooted_native_log_macro_braced(self):
        s=(SRC/"ForestArtNative.cpp").read_text(encoding="utf-8-sig")
        # UE_LOG expands to a braced macro body; loose semicolon before else
        # was the actual MSVC C2181 failure. Both readbacks must stay intact.
        import re
        pattern=r"if\(GroundAccentLiving\(Group.Kind\)\)\s*\{\s*UE_LOG\([^\n]+STUDIO_GROUND_ACCENT_ROOTED_BATCH[^\n]+D\[20\],D\[21\],D\[22\],D\[23\]\);\s*\}\s*else\s*\{\s*UE_LOG\([^\n]+STUDIO_CC0_ROOTED_BATCH[^\n]+D\[20\],D\[21\],D\[22\],D\[23\]\);\s*\}"
        self.assertIsNotNone(re.search(pattern,s))
        self.assertNotRegex(s,r'else\s+UE_LOG')
    def test_exact_receipt_generation_no_release(self):
        s=(ROOT/"Tools/WildwoodStudio/GroundArtTrialReceipt.py").read_text(encoding="utf-8-sig")
        compile(s,"receipt","exec")
        for x in ('approved_for_private_native_trial','author_sha256','MPC_SHA','sha(src)==sha(dst)','runtime_release_authority','NOT_RUN','out.open("x"'):
            self.assertIn(x,s)
if __name__=="__main__":unittest.main()

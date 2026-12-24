import importlib.util
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
R=ROOT/"Source/UnwrittenLands/WildwoodStudio"
spec=importlib.util.spec_from_file_location("hornbeam_receipt",ROOT/"Tools/StudioHornbeamTrialReceipt.py")
receipt=importlib.util.module_from_spec(spec);spec.loader.exec_module(receipt)
class HornbeamTrial(unittest.TestCase):
    def test_no_unqualified_admission(self):
        p=(R/"HornbeamTrialSources.h").read_text(encoding="utf8")
        n=(R/"ForestArtNative.cpp").read_text(encoding="utf8")
        self.assertIn("ApprovedMask=0",p)
        self.assertIn('ApprovedReceiptSHA1[]=TEXT("")',p)
        self.assertIn('ApprovedReceiptSHA256[]=TEXT("")',p)
        self.assertIn("HornbeamRequested()&&!PrivateHornbeam",n)
        self.assertIn("BytesToHex(Hash,20).Equals(ApprovedReceiptSHA1",n)
        with self.assertRaises(AssertionError):receipt.qualified_motion({"status":"BLOCKED"})
    def test_original_static_owner_and_no_vector_mpc_guess(self):
        p=(R/"HornbeamTrialSources.h").read_text(encoding="utf8")
        n=(R/"ForestArtNative.cpp").read_text(encoding="utf8")
        for mesh in receipt.PACKAGES:self.assertIn(mesh,p)
        for s in ("ExactHornbeam","HasValidNaniteData","NewObject<UInstancedStaticMeshComponent>","Batch->SetEvaluateWorldPositionOffset(true)","StudioHornbeamNative","Hornbeam trunk proxy failed","SetScalarParameterValue(TEXT(\"Wind Noise\")"):
            self.assertIn(s,n)
        self.assertNotIn('SetVectorParameterValue(TEXT("Wind Direction")',n)
        self.assertIn("if((CC0(K)&&!CC0Enabled())||StaticMature(K))continue",n)
if __name__=="__main__":unittest.main()

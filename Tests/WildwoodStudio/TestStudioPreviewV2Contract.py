from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]
class Contract(unittest.TestCase):
    def test_explicit_gated_route_and_legacy_v1_scope(self):
        s=(R/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
        self.assertIn('if(ReviewedV2Requested())return ReviewedV2CommandMask()!=ReviewedPreview::PublicDefault;',s)
        self.assertIn('Name.StartsWith(TEXT("WayfinderTest-Studio-V2-"))',s)
        self.assertIn('FPaths::IsSamePath(Dir,Root/TEXT("StudioPlayerProfile"))',s)
        self.assertIn('StudioLocalPreviewV1',s)
    def test_exact_owner_evidence_contract(self):
        s=(R/'Source/UnwrittenLands/WildwoodStudio/StudioPreviewV2Contract.h').read_text()
        self.assertIn('PublicDefault=0',s);self.assertIn('StudioPlayerProfileV2',s)
        self.assertIn('C.Exact!=Q.Exact||C.Features!=Q.Features',s)
        self.assertIn('Q.PhysicalRegions!=8',s);self.assertIn('Seen==C.Features',s)
        self.assertIn('!P.ActualNativePass',s)
if __name__=='__main__':unittest.main()

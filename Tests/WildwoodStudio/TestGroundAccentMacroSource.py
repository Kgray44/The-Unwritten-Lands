import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class MacroSourceTests(unittest.TestCase):
    def test_explicit_separate_normal_macro(self):
        s=(ROOT/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp").read_text(encoding="utf8")
        for term in ("StudioGroundAccentMacro","StudioGroundArtTrial","StudioGroundArtVariations","StudioGroundAccentPositions","StudioGroundLifeWitness","0xeb21d94886ba946full","0x665a67b552c794adull","0xf8b93dd8ec9107a1ull","Distance<1.5||Distance>2.5","SelectedNative(false)","SelectedNative(true)","FirstPersonWalk()","StudioMacroClearView(Eye,Upper,T.Id)","RejectedSeats.Add(MacroSeatM)","TargetBounds.Max.Z","optical_visibility=0","ProjectWorldLocationToScreen","StudioCoverageResident(MacroSeatM","GetNumResidentMips()!=Texture->GetNumMips","MacroWindSample<4","DryCorridor(WalkOrigin","contact_claim=0"):
            self.assertIn(term,s)
        self.assertIn("ReleaseMacroTextures()",s)
        self.assertIn("optical_motion=0",s)
        self.assertNotIn("SetStudioWind(",s)
        self.assertIn('TEXT("StudioGroundAccentMacro")',(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioRoute.h").read_text(encoding="utf8"))
    def test_parser_source(self):
        s=(ROOT/"Tests/WildwoodStudio/GroundAccentMacroEvidence.py").read_text(encoding="utf-8-sig")
        compile(s,"macro-parser","exec")
        for term in ("exact_target_contact_proxy_observed","rendered_differential_motion","len(shots)!=15","math.dist(baseline","actual_materials"):
            self.assertIn(term,s)
if __name__=="__main__":unittest.main()

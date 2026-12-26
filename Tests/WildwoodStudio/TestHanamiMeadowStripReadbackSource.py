from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class MeadowStripSource(unittest.TestCase):
    def test_private_guard_and_existing_station(self):
        scope=(ROOT/"StudioHanamiPreview02Native.cpp").read_text(encoding="utf8")
        world=(ROOT/"StudioWorld.cpp").read_text(encoding="utf8")
        self.assertIn('TEXT("StudioHanamiPreview02MeadowStripReadback")',scope)
        self.assertIn('meadow_strip_fixture_only',scope)
        self.assertIn('!SharedSwardFollow||!HasLandscapeGeo||!RichMapComposite||LandscapePhoto||HasMappedWave',scope)
        self.assertEqual(world.count('ReadMeadowStrip(*this,Run,*Surface,LocalM,SampleIndex)'),1)
        self.assertIn('if(FieldSurvey&&FParse::Param',world)
    def test_native_root_and_habitat_truth(self):
        cpp=(ROOT/"StudioSharedSwardNative.cpp").read_text(encoding="utf8")
        native=cpp.split('bool FStudioSharedSward::StripWitness(',1)[1].split('void FStudioSharedSward::End(',1)[0]
        for token in ('G::Habitat(H,Light,Patch)','SwardPatch(X,Y,Seed)','Clear.Blade(X,Y,.004)','E::OpenOpportunity','A::GroundLightAt','S.Cells','C.Accepted','R.BottomX,R.BottomY,R.BottomZ','actual_committed_gpu_row=1','raw_projection_unknown','raster_frame_claim=0','Readback!=Bytes','actual_committed=1'):
            self.assertIn(token,native)
        self.assertNotIn('S.Pending.',native)
        self.assertNotIn('UpdateGroups(',native)
        self.assertNotIn('MoveTemp(S.Pending)',native)
        self.assertNotIn('SetCustomData',native)
    def test_fixed_bounds(self):
        x=(ROOT/"HanamiMeadowStripDiagnostic.h").read_text(encoding="utf8")
        for token in ('Bins=16,SamplesPerBin=4','MaxRootRecords=65536','RawSourceProjectionM2=-1.','root','Seen.emplace'):
            self.assertIn(token.lower(),x.lower())
if __name__=="__main__":unittest.main()

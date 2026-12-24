import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]
class WindOwner(unittest.TestCase):
    def test_admission_uses_world_owner_not_unresolved_amplitude(self):
        p=(R/'Source/UnwrittenLands/Verdant/LanternPalette.cpp').read_text()
        a=(R/'Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp').read_text()
        self.assertIn('bool HasDynamicWind(UWorld* World)',p)
        self.assertIn('return DynamicWind(World)!=nullptr',p)
        self.assertIn('HasDynamicWind(Owner.GetWorld())',a)
        self.assertNotIn('DynamicWindAmplitude(Owner.GetWorld())<0.',a)
        self.assertIn('Batch->SetTransformProvider(Provider)',a)
    def test_real_render_requires_resolved_wind_and_independent_visits(self):
        p=(R/'Source/UnwrittenLands/UI/WayfinderStudioReview.cpp').read_text()
        t=(R/'Tools/StudioNative.py').read_text()
        self.assertIn('!FMath::IsFinite(Amp)||Amp<0.',p)
        self.assertIn('Wind>.05&&Amp<=0.',p)
        self.assertIn('STUDIO_WIND_OWNER phase=',p)
        self.assertIn('["1","3"]',t)
        self.assertIn('Native wind provider must resolve after rendering each real visit',t)
if __name__=='__main__':unittest.main()

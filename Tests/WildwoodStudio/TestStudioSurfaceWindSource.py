import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class SurfaceWindSource(unittest.TestCase):
    def test_native_shared_owner_and_optical_only(self):
        native=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioSurfaceWindNative.h').read_text()
        field=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioSurfaceWindField.h').read_text()
        world=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
        route=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
        ui=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text(errors='replace')
        for text in ('Isle.WindAt(Time)','Isle.GustAt(P,T)','Isle.SampleAtmosphere(P,Here)','Air.Wind.x','Air.GustEnvelope','Air.Id.WeatherRevision','Contact.Water.SurfaceZ:Contact.FloorZ)+50.','material_bound=0 flow_solved=0'):
            self.assertIn(text,native)
        for text in ('SetScalarParameterValue','SetVectorParameterValue','SetTextureParameterValue','RandRange'):
            self.assertNotIn(text,native)
        self.assertIn('Time-Seconds>MaxAgeS',field)
        self.assertIn('if(!(N.Id==Id))',field)
        optical=field.split('inline double OpticalResponse',1)[1].split('inline Node Interpolate',1)[0]
        self.assertNotIn('N.Gust',optical)
        self.assertIn('Stage==TEXT("CoverageBank")',world)
        self.assertIn('StudioWaterLocalAirWitness',route)
        self.assertIn('actual shared near-surface owner wind witness',ui)
if __name__=='__main__':unittest.main()

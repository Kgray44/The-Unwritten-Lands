from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
class WaterWeatherWitnessSource(unittest.TestCase):
    def test_owner_argument_scope_is_not_production(self):
        h=(R/"WildwoodStudio/StudioWaterWeatherWitness.h").read_text()
        for marker in ("WITH_EDITOR && UE_BUILD_DEVELOPMENT","NM_Standalone","FApp::IsUnattended()","StudioWaterWeatherWitness","StudioWaterWeather=","D:/UnwrittenLands/Tests","WayfinderTest-Studio-WaterAB-","FVector2D::ZeroVector","FVector2D(3.,1.)"):
            self.assertIn(marker,h)
        self.assertIn("if(StudioRun)if(const auto Fixed=WildwoodStudio::WaterWeatherWitness::FixedWind(GetWorld(),HasAuthority());Fixed.IsSet())return Fixed.GetValue()",(R/"WindFront.cpp").read_text())
        self.assertIn("SourceWind=Fixed.GetValue()",(R/"CoastSound.cpp").read_text())
        s=(R/"WildwoodStudio/StudioWorld.cpp").read_text()
        self.assertIn("STUDIO_WATER_WEATHER_WITNESS",s);self.assertIn("if(!Wind.Equals(Fixed.GetValue(),1.e-6))return false",s)
        self.assertNotIn("WindVelocity=Fixed",s)
if __name__=="__main__":unittest.main()

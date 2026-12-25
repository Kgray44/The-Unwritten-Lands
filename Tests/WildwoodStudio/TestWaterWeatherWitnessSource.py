from pathlib import Path
import unittest,re,sys
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"Tools"))
from StudioWaterWeatherAdmission import COVERAGE_PREFIX,PROFILE_PREFIX,REQUIRED_FLAGS,profile_name,validate_flags
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
class WaterWeatherWitnessSource(unittest.TestCase):
    def test_owner_argument_scope_is_not_production(self):
        h=(R/"WildwoodStudio/StudioWaterWeatherWitness.h").read_text()
        for marker in ("WITH_EDITOR && UE_BUILD_DEVELOPMENT","NM_Standalone","FApp::IsUnattended()","StudioWaterWeatherWitness","StudioWaterWeather=","D:/UnwrittenLands/Tests",PROFILE_PREFIX,"FVector2D::ZeroVector","FVector2D(3.,1.)"):
            self.assertIn(marker,h)
        self.assertIn("if(StudioRun)if(const auto Fixed=WildwoodStudio::WaterWeatherWitness::FixedWind(GetWorld(),HasAuthority());Fixed.IsSet())return Fixed.GetValue()",(R/"WindFront.cpp").read_text())
        self.assertIn("SourceWind=Fixed.GetValue()",(R/"CoastSound.cpp").read_text())
        s=(R/"WildwoodStudio/StudioWorld.cpp").read_text()
        self.assertIn("STUDIO_WATER_WEATHER_WITNESS",s);self.assertIn("if(!Wind.Equals(Fixed.GetValue(),1.e-6))return false",s)
        self.assertNotIn("WindVelocity=Fixed",s)
    def test_water_profile_is_exact_existing_coverage_child_namespace(self):
        route=(R/"UI/WayfinderStudioCoverageReview.cpp").read_text()
        witness=(R/"WildwoodStudio/StudioWaterWeatherWitness.h").read_text()
        self.assertIn('FPaths::GetCleanFilename(Dir).StartsWith(TEXT("'+COVERAGE_PREFIX+'"))',route)
        self.assertIn('const FString Name=FPaths::GetCleanFilename(Directory);',witness)
        self.assertIn('const bool ExactPrefix=Sightline?Name.StartsWith(TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-WaterClearFilm-")):Name.StartsWith(TEXT("'+PROFILE_PREFIX+'"));',witness)
        self.assertIn('const bool Sightline=FParse::Param(Args,TEXT("StudioWaterClearFilmSightline"));',witness)
        self.assertIn('||!ExactPrefix)return {};',witness)
        for flag in ("StudioHanamiYoshinoTrial","StudioHanamiMappedV7","StudioHanamiWalk"):
            self.assertIn('!FParse::Param(Args,TEXT("'+flag+'"))',witness)
        self.assertIn('FPaths::IsSamePath(FPaths::GetPath(Directory),TEXT("D:/UnwrittenLands/Tests"))',witness)
        self.assertTrue(PROFILE_PREFIX.startswith(COVERAGE_PREFIX))
        self.assertNotIn('WayfinderTest-Studio-WaterAB-',witness)
        required=re.search(r'for\(const TCHAR\* Required:\{([^}]+)\}\)',witness)
        self.assertIsNotNone(required)
        self.assertEqual(tuple(re.findall(r'TEXT\("([^"]+)"\)',required.group(1))),REQUIRED_FLAGS)
        for name in ("WildwoodStudioCoverage","WaymarkTest","RenderOffscreen"):
            self.assertIn('FParse::Param(Args,TEXT("'+name+'"))',route)
        for weather in ("calm","breeze"):
            args=["-"+k for k in REQUIRED_FLAGS]+["-StudioWaterWeather="+weather,"-UserDir=D:/UnwrittenLands/Tests/"+profile_name("new-source-01", "Original")]
            self.assertTrue(validate_flags(args,weather))
            with self.assertRaises(ValueError):validate_flags([a for a in args if a!="-WildwoodStudioCoverage"],weather)
            with self.assertRaises(ValueError):validate_flags([a.replace(PROFILE_PREFIX,"WayfinderTest-Studio-WaterAB-") for a in args],weather)

if __name__=="__main__":unittest.main()

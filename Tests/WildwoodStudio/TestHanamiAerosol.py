"""Source and synthetic physics/parser tests; no native result claimed."""
import math,unittest
from pathlib import Path
from HanamiAerosolEvidence import scales,matched
ROOT=Path(__file__).resolve().parents[2]
class Aerosol(unittest.TestCase):
    def test_single_concentration_preserves_aerosol_single_scattering_albedo(self):
        for s,a in ((.003996,.000444),(.005,.002),(.002,0.)):
            f=.65
            self.assertAlmostEqual((f*s)/(f*s+f*a),s/(s+a))
            self.assertAlmostEqual((f*s+f*a)/(s+a),f)
            self.assertAlmostEqual(math.exp(-100*(f*s+f*a)),math.exp(-100*(s+a))**f)
    def test_exact_scale_and_other_fields(self):
        x=dict(mie_scatter=".003996",mie_absorb=".000444",rayleigh_scale="1",mie_g=".8")
        y=dict(x,mie_scatter=str(.003996*.65),mie_absorb=str(.000444*.65))
        scales(x,y,.65)
        with self.assertRaises(ValueError):scales(x,dict(y,mie_absorb=x["mie_absorb"]),.65)
        with self.assertRaises(ValueError):scales(x,dict(y,mie_g=".85"),.65)
    def test_pair_no_sky_or_light_owner_change(self):
        a=dict(arm="baseline",authored={"x":"1"},actual_light=["a"],actual_sky_lower=["b"],actual_cloud_flags=["1"],actual_wind=["6,2"])
        b=dict(a,arm="clear65")
        self.assertFalse(matched(a,b)["release_eligible"])
        with self.assertRaises(ValueError):matched(a,dict(b,actual_light=["other"]))
    def test_native_private_only_readback_and_two_setters(self):
        s=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioLightingStudy.cpp").read_text()
        a=s.split('if(FParse::Value(FCommandLine::Get(),TEXT("StudioAtmosphereAerosol="),AerosolArm))',1)[1].split('FString ShaftArm;',1)[0]
        self.assertEqual(a.count('->Set'),2)
        self.assertIn("SetMieScatteringScale",a);self.assertIn("SetMieAbsorptionScale",a)
        self.assertIn('ReadAerosolSource(*Atm,TEXT("AuthoredBefore")',a)
        self.assertIn("r.SkyAtmosphere.UseCookedLUTs",a)
        self.assertIn("authored_art_direction_or_invalid_aerosol",a)
        self.assertNotIn("SetIntensity",a);self.assertNotIn("SetFog",a)
        self.assertIn("HanamiAttendedPreviewRequested()||LocalPreviewRequested()",s)
        self.assertIn("AerosolStudy.Lease==this&&IsInGameThread()",s)
        self.assertIn("STUDIO_AEROSOL_RENDER",s)
if __name__=="__main__":unittest.main()

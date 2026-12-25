"""Independent shaft-only diagnostic: not an image acceptance or native run."""
import math
from pathlib import Path
import unittest

ROOT=Path(__file__).resolve().parents[2]
S=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioLightingStudy.cpp").read_text(encoding="utf8")

def hg(g, degrees):
    c=math.cos(math.radians(degrees))
    return (1-g*g)/(4*math.pi*(1+g*g-2*g*c)**1.5)

class ShaftStudy(unittest.TestCase):
    def test_phase_direction_and_energy(self):
        self.assertGreater(hg(.45,23)/hg(.2,23),1.9)
        self.assertLess(hg(.45,90)/hg(.2,90),.7)
        for g in (.2,.45):
            # midpoint integration in cos(theta); actual normalized phase, not extra light.
            n=100000
            val=sum((1-g*g)/(4*math.pi*(1+g*g-2*g*(-1+(i+.5)*2/n))**1.5) for i in range(n))*4*math.pi/n
            self.assertAlmostEqual(val,1,places=7)
    def test_only_phase_mutates(self):
        arm=S.split('if(FParse::Value(FCommandLine::Get(),TEXT("StudioShaftPhaseStudy="),ShaftArm))',1)[1].split('if(FParse::Param(FCommandLine::Get(),TEXT("StudioDirectKeyWitness"))',1)[0]
        self.assertIn("ShaftPhase.Expected=Trial?.45f:ShaftPhase.Original", arm)
        self.assertEqual(arm.count("->Set"),1)
        self.assertIn("if(Trial)Fog->SetVolumetricFogScatteringDistribution",arm)
        for guard in ("StudioReferenceVolume","StudioLightTransport=","StudioFixedEV=","StudioTransportSequence","StudioDirectKeyTrial","StudioHighlightContrastTrial","VolumetricFogDistance,6000.f"):
            self.assertIn(guard,arm)
        self.assertIn("if(Owned&&ShaftPhase.Expected!=ShaftPhase.Original)",S)
        self.assertIn("ShaftPhase.Lease==this&&ShaftPhase.World.Get()==Owner.GetWorld()",S)
        self.assertIn("camera_sun_cos",S)
        self.assertIn("r.Lumen.HardwareRayTracing.LightingMode",S)

if __name__=="__main__":
    unittest.main()

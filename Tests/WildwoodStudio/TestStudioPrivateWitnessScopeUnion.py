from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class Union(unittest.TestCase):
    def test_ordinary_rejects_every_private_new_route(self):
        s=(R/"StudioRoute.h").read_text()
        for name in ("StudioShrub03OpticalWitness","StudioShelfTileableRockPair","StudioFernTransmissionTrial","StudioFernTransmissionMotion","StudioBermudaMeasuredPacking","StudioControlledGustDetail","StudioGustSurfaceBuffer="):
            self.assertIn(f'TEXT("{name}")',s)
    def test_private_route_interlocks(self):
        b=(R/"StudioBermudaTrialNative.cpp").read_text().split("bool Scope(",1)[1].split("return true;",1)[0]
        g=(R/"StudioGroundNative.cpp").read_text().split("if(bShelfTileablePair){",1)[1].split("else if(bTileable||bTileableWitness)",1)[0]
        s=(R/"StudioShrubOpticalNative.cpp").read_text().split("StudioShrub03OpticalWitness",1)[1].split("return true;",1)[0]
        for text,names in [(b,("StudioShrub03OpticalWitness","StudioShelfTileableRockPair","StudioFernTransmissionTrial","StudioControlledGustDetail","StudioGustSurfaceBuffer=")),(g,("StudioShrub03OpticalWitness","StudioFernTransmissionTrial","StudioBermudaMeasuredPacking","StudioControlledGustDetail","StudioGustSurfaceBuffer=")),(s,("StudioShelfTileableRockPair","StudioBermudaMeasuredPacking","StudioControlledGustDetail","StudioGustSurfaceBuffer="))]:
            for name in names:self.assertIn(f'TEXT("{name}")',text)
if __name__=="__main__":unittest.main()

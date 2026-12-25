import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class RockShelfSiteAdmission(unittest.TestCase):
    def test_private_and_exact_geometry(self):
        w=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
        g=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.cpp').read_text()
        r=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
        u=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
        self.assertIn('Kind==3&&FParse::Param',w)
        for x in ('Raise>.05&&Raise<=.24001','FMath::Abs(Raise)<.0001','Q.Face>=I.size()/3','VA*Base(A)+VB*Base(B)+VC*Base(C)','SurfaceSample(Run.Mesh.X(Vertex),Run.Mesh.Y(Vertex))','STUDIO_ROCK_SHELF_SITE','StudioCoverageSeat(Candidate.LocalM,nullptr,Seat)','>.05)continue'):
            self.assertIn(x,w)
        self.assertIn('Q.Slope>(ShelfSite?.60:.65)',w)
        self.assertIn('ShelfTrial?(HasX||HasY)',w)
        self.assertIn('ShelfSite&&!ShelfTrial&&(X!=ShelfX||Y!=ShelfY)',w)
        self.assertIn('StudioRockShelfSiteWitness',r)
        hydraulic=(ROOT/'Tests/WildwoodStudio/HydraulicEvidence.py').read_text()
        self.assertIn('rock_shelf=False',hydraulic)
        self.assertIn('digest==("98e99820" if rock_shelf else "eb983d61")',hydraulic)
        self.assertIn('unexpected experimental physical terrain',hydraulic)
        self.assertIn('bShelfSite&&(!FParse::Param(Args,TEXT("StudioHydraulicWitness"))',g)
        self.assertIn('bRockShelf||bShelfSite',g)
        self.assertIn('WayfinderTest-Studio-Coverage-SteepSlope-',g)
        self.assertEqual(u.count('Region==3&&FParse::Param(Args,TEXT("StudioRockShelfSiteWitness"))?.10:3.3'),2)
if __name__=='__main__':unittest.main()

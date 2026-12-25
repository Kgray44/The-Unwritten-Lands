import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class RootAprons(unittest.TestCase):
    def test_native_scale_append_only(self):
        h=(R/'ForestArt.h').read_text()
        for x in ('RootLitterAprons=false','RootApronCap=10','plan.Items.size()>=TileBudget','Contact::None,parent.Id','d->HeightM*scale-(.033+.017','RootApronSupport(p,*d,sampler)','root apron'):
            if x!='root apron': self.assertIn(x,h)
        self.assertIn('metrics->RootLitterAprons&&!farOnly',h)
        self.assertIn('for(double a:{-1.,0.,1.})for(double b:{-1.,0.,1.})',h)
        self.assertIn('parentCount>=3',h)
    def test_native_scope_and_support(self):
        s=(R/'ForestArtNative.cpp').read_text()
        for x in ('RootApronCommandScope','WayfinderTest-Studio-Coverage-RootAprons-','StudioRootLitterAprons','STUDIO_ROOT_APRON_INSTANCE','Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision','Batch->CanEverAffectNavigation()','SeatErrorCm>1.3','Actual.TransformPosition(Heel+FVector','TerrainSurface->LineTraceComponent'):
            self.assertIn(x,s)
        self.assertIn('TEXT("StudioRootLitterAprons")',(R/'StudioRoute.h').read_text())
        self.assertIn('TEXT("StudioRootLitterAprons")',(R/'StudioHumidFloorScope.h').read_text())
if __name__=='__main__':unittest.main()

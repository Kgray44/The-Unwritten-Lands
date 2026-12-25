import unittest,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'Tools'))
from StudioGustSeriesReview import crossing,first_front,optical_lead
class GustSeries(unittest.TestCase):
    def test_stationary_front_order_and_negative(self):
        t=[i*.1 for i in range(70)]
        g=[]
        for start in (12,20,28):
            g.append([min(.8,max(.05,(i-start)*.11)) for i in range(70)])
        f=first_front(t,g);self.assertIsNotNone(f)
        self.assertIsNone(first_front(t,[g[2],g[1],g[0]]))
        self.assertIsNone(first_front(t,[[.05]*70]*3))
        self.assertIsNone(first_front(t,[[.8]*70]*3))
        self.assertIsNone(first_front(t[:15]+t[20:], [v[:15]+v[20:] for v in g]))
    def test_conservative_optical_completion(self):
        front={'onset_brackets_s':[(1.5,1.6),(2.5,2.6),(4.0,4.1)]}
        intervals=[(i*.2,i*.2+.05) for i in range(25)]
        r=[.02 if i<10 else .06 for i in range(25)]
        x=optical_lead(intervals,r,front);self.assertTrue(x['positive_lead_candidate']);self.assertFalse(x['sail_load_qualified'])
        self.assertIsNone(optical_lead(intervals,[.02]*25,front))
        self.assertIsNone(optical_lead([(a,b+.3) for a,b in intervals],r,front))
    def test_private_actual_bound_source(self):
        ui=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
        native=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioSurfaceWindTextureNative.h').read_text()
        route=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
        self.assertIn('WayfinderTest-Studio-Coverage-WaterAB-GustSeries-',ui)
        self.assertIn('FVector::Dist(Eye,View->GetCameraLocation())>1.',ui)
        self.assertIn('Site->StudioGroundTextureReadback(TEXT("WaterGustSeriesBegin"),true)',ui)
        self.assertIn('Site->StudioGroundTextureReadback(TEXT("WaterGustSeriesEnd"),true)',ui)
        self.assertIn('actual gust station patch occluded',ui)
        self.assertIn('StationSeriesNext=Now+.1',native)
        self.assertIn('bStationSeriesActive&&Now<StationSeriesStart+24.',native)
        self.assertIn('NextShot=Clock+.25',ui)
        self.assertIn('if(!PC->FirstPersonWalk())Tap(EKeys::V)',ui)
        self.assertIn('APlayerCameraManager* View=PC->PlayerCameraManager.Get()',ui)
        self.assertNotIn('GustNextSample',ui)
        self.assertIn('StudioWaterGustSeries',route)
        self.assertIn('SampleOwnerNode(Isle',native)
        self.assertIn('Display=Interpolate',native)
        self.assertIn('fallback=%d gpu_pixels_verified=0 flow_solved=0',native)
if __name__=='__main__':unittest.main()

import sys,unittest,math
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'Tools'))
import StudioGustSeriesReview as G
class Test(unittest.TestCase):
 def test_streamline_and_old_baseline(self):
  s=G.STREAMLINE_STATIONS
  self.assertAlmostEqual(math.dist(s[0],s[1]),8)
  self.assertAlmostEqual(math.dist(s[1],s[2]),8)
  self.assertAlmostEqual((s[1][0]-s[0][0])/(s[1][1]-s[0][1]),3)
  t=[i*.1 for i in range(100)];g=[[0 if i<j else min(1,(i-j)*.06) for i in range(100)] for j in (10,25,40)]
  self.assertIsNotNone(G.first_front(t,g))
  self.assertIsNone(G.first_front(t,[g[0],g[2],g[1]]))
 def test_source(self):
  d=R/'Source/UnwrittenLands/WildwoodStudio';h=(d/'StudioGustStreamline.h').read_text()
  for v in ('Deadline=Now+45.','Count>=10','Now-Previous>.18','MeanMatches','GetSafeNormal()'):self.assertIn(v,h)
  c=(R/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text();self.assertIn('STUDIO_GUST_QUIET_HOLD',c);self.assertIn('STUDIO_GUST_QUIET_SAMPLE',c)
  self.assertIn('StudioGustWaterMaskStart.png',c);self.assertIn('StudioGustWaterMaskEnd.png',c)
  self.assertIn('VMI_VisualizeBuffer',c);self.assertIn('VMI_Lit',c)
 def test_calm_negative_control_gate(self):
  a={'streamline':True,'projected_wet_polygons':[],'gust':[[0.]*20]*3,'owner_speed_ms':[[0.]*20]*3,'fallback_samples':0,'actual_temporal_water_disruption':[[.01]*20]*3,'frame_intervals_s':[[i*.25,i*.25+.01] for i in range(21)]}
  b={**a,'front_candidate':{},'optical_lead_candidate':{'positive_lead_candidate':True}}
  self.assertEqual(G.compare_streamline_calm(a,b)['status'],'CANDIDATE_REQUIRES_MANUAL_WATER_REVIEW')
  a['actual_temporal_water_disruption']=[[.01]*8+[.05]*12]*3
  self.assertEqual(G.compare_streamline_calm(a,b)['status'],'HOLD_NO_COHERENT_POSITIVE_LEAD')
if __name__=='__main__':unittest.main()

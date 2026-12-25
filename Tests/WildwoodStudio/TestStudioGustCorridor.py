import sys,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'Tools'))
import StudioGustSeriesReview as G

class Test(unittest.TestCase):
 def candidate(self,i,wet,visible,probes):
  x,y=G.CORRIDOR_CANDIDATES[i]
  return dict(index=str(i),start_m=f'{x:.3f},{y:.3f}',wet=str(int(wet)),visible=str(int(visible)),probes=str(probes),min_depth_cm='10.000000' if wet else '0.000000',rejected_m='0.000000,0.000000',reason='admissible' if visible else 'fixed_camera' if wet else 'physical_water_probe')
 def selected(self,i):
  x,y=G.CORRIDOR_CANDIDATES[i]
  return dict(index=str(i),start_m=f'{x:.3f},{y:.3f}',probes=str(G.CORRIDOR_PROBES),min_depth_cm='10.000000',direction='3,1',spacing_m='8.000',patch_m='3.000',strip_m='3.000',sample_m='.250',actual_owner='1',fixed_camera='1')
 def test_ordered_actual_candidate_and_bad_replays(self):
  c=[self.candidate(0,False,False,5),self.candidate(1,True,False,G.CORRIDOR_PROBES),self.candidate(2,True,True,G.CORRIDOR_PROBES)]
  rows={'STUDIO_GUST_CORRIDOR_CANDIDATE':c,'STUDIO_GUST_CORRIDOR_SELECTED':[self.selected(2)]}
  fit,hold=G.corridor_evidence(lambda n:rows.get(n,[]))
  self.assertIsNone(hold);self.assertEqual(fit['index'],2);self.assertEqual(fit['probes'],1352)
  p=G.corridor_stations(fit);self.assertAlmostEqual((p[2][0]-p[0][0])/(p[2][1]-p[0][1]),3.)
  c[0]['probes']='0'
  with self.assertRaises(AssertionError):G.corridor_evidence(lambda n:rows.get(n,[]))
  c[0]['probes']='5';c[1]['visible']='1'
  with self.assertRaises(AssertionError):G.corridor_evidence(lambda n:rows.get(n,[]))
 def test_exhaustion_and_pair_mismatch_hold(self):
  rows={'STUDIO_GUST_CORRIDOR_CANDIDATE':[self.candidate(i,False,False,3) for i in range(169)],'STUDIO_GUST_CORRIDOR_HOLD':[dict(reason='no_physical_visible_corridor',candidates='169')]}
  fit,hold=G.corridor_evidence(lambda n:rows.get(n,[]));self.assertIsNone(fit);self.assertEqual(hold['native_candidates'],169)
  rows['STUDIO_GUST_CORRIDOR_CANDIDATE'].pop()
  with self.assertRaises(AssertionError):G.corridor_evidence(lambda n:rows.get(n,[]))
  rows={'STUDIO_GUST_CORRIDOR_CANDIDATE':[self.candidate(0,True,True,G.CORRIDOR_PROBES)],'STUDIO_GUST_CORRIDOR_HOLD':[dict(reason='paired_candidate_mismatch',actual='0',expected='1')]}
  fit,hold=G.corridor_evidence(lambda n:rows.get(n,[]));self.assertEqual(hold['reason'],'paired_candidate_mismatch')
 def test_actual_owner_scope_and_no_mask_weakening(self):
  s=(R/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text(encoding='utf8')
  h=(R/'Source/UnwrittenLands/WildwoodStudio/StudioGustCorridor.h').read_text(encoding='utf8')
  t=(R/'Source/UnwrittenLands/WildwoodStudio/StudioSurfaceWindTextureNative.h').read_text(encoding='utf8')
  p=(R/'Tools/StudioGustSeriesReview.py').read_text(encoding='utf8')
  self.assertIn('Site->WaterAt(FVector(Q.X*100.,Q.Y*100.,0.),Clock)',s)
  self.assertIn('Water.Valid&&Water.IsCreek&&!Water.HasSwell',s)
  self.assertIn('CandidateIndex!=unsigned(ExpectedIndex)',s)
  self.assertLess(s.index('STUDIO_GUST_CORRIDOR_SELECTED'),s.index('STUDIO_GUST_QUIET_FIRST'))
  self.assertIn('!GustStreamline::HasCorridor()',t)
  self.assertIn('FullSamples=PatchSamples+StripSamples',h);self.assertIn('D<=2.5',h)
  self.assertIn('m.sum()>=24 and frac>=.70',p)
  self.assertIn('actual[0]&actual[1]',p);self.assertIn('Actual native paired corridor mismatch',p)
if __name__=='__main__':unittest.main()

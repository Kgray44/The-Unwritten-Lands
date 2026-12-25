from pathlib import Path
import copy,sys,unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'Tools'))
import StudioWaveActionCalibration as C
def fixture():
 data={'kind':'synthetic_math_fixture','measurement_quantity':'directional_surface_slope_variance_SI','friction_quantity':'measured_friction_velocity_ms','research_B':.008,'source_records':[{'id':'A','sha256':'a'*64},{'id':'B','sha256':'b'*64}],'intervals':[]}
 for source,split,speed in [('A','train',3.162),('B','holdout',5.692)]:
  u=C.friction_prior(speed);dt=.25
  for i in range(40):
   beta=C.growth(i,u,speed,0.);loss=4*C.NUW*C.k(i)**2;rate=beta-loss
   basis=C.RHOA*u*u*speed if beta>0 else 0.;seed=.0001*basis
   E0=C.scale(i)*.000001;div=0.
   E1=(E0*(1+rate*dt*.5)+dt*(seed-div))/(1-rate*dt*.5)
   data['intervals'].append({'source_id':source,'split':split,'interval_id':'0','duration_s':dt,'wind_x_ms':speed,'wind_y_ms':0.,'measured_ustar_ms':u,'height_m':.5,'depth_m':3.,'fetch_m':12.,'bin':i,'slope_variance_start':E0/C.scale(i),'slope_variance_end':E1/C.scale(i),'measured_energy_flux_divergence_Wm2':div,'rate_uncertainty_Wm2':1e-7})
 return data
class TestCalibration(unittest.TestCase):
 def test_exact_synthetic_residual_and_independent_holdout(self):
  d=fixture()
  with self.assertRaises(ValueError):C.evaluate(d)
  r=C.evaluate(d,True)
  self.assertEqual(r['status'],'SYNTHETIC_MATH_ONLY')
  self.assertTrue(r['all_rate_checks_within_supplied_uncertainty'])
  self.assertFalse(r['inland_calibrated']);self.assertFalse(r['seed_source_ready_for_runtime'])
  self.assertTrue(all(abs(x['seed_work_fraction']-.0001)<1e-10 for x in r['fits'] if x['seed_identified']))
 def test_holdout_mismatch_reported_not_fit(self):
  d=fixture();d['intervals'][40]['slope_variance_end']+=.00001
  self.assertFalse(C.evaluate(d,True)['all_rate_checks_within_supplied_uncertainty'])
 def test_no_incomplete_bins_or_duplicate_sources(self):
  d=fixture();d['intervals'].pop()
  with self.assertRaises(ValueError):C.evaluate(d,True)
  d=fixture();d['source_records'][1]['sha256']=d['source_records'][0]['sha256']
  with self.assertRaises(ValueError):C.evaluate(d,True)
 def test_no_screenshot_or_unverified_phys_source(self):
  d=fixture();d['measurement_quantity']='encoded_worldnormal_pixels'
  with self.assertRaises(ValueError):C.evaluate(d,True)
  d=fixture();d['kind']='physical_observation'
  for r in d['source_records']:r['local_raw_file']=r'D:\UnwrittenLands\Evidence\no-such-physical-sensor-file';r['reference']='https://example.com/';r['instrument_method']='laser_surface_profiling'
  with self.assertRaises(ValueError):C.evaluate(d)
if __name__=='__main__':unittest.main()

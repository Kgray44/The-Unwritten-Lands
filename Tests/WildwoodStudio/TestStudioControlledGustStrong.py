from pathlib import Path
import unittest,sys,math
R=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(R/'Tools'))
import StudioControlledGustFrontReview as F
class StrongGust(unittest.TestCase):
 def test_native_owner_contract(self):
  field=(R/'Source/UnwrittenLands/Atmosphere/LivingField.h').read_text()
  w=(R/'Source/UnwrittenLands/Atmosphere/WorldAir.cpp').read_text()
  n=(R/'Source/UnwrittenLands/WildwoodStudio/StudioControlledGustFrontNative.h').read_text()
  self.assertIn('double GustFractionMax=.12;',field)
  self.assertIn('Between(q.GustFractionMax,0.,1.)',field)
  self.assertIn('speed*q.GustFractionMax*q.Gust',field)
  self.assertIn('1.+q.GustFractionMax*q.Gust',field)
  self.assertIn('if(StudioRun&&WildwoodStudio::GustFrontWitness::StrongScope',w)
  self.assertIn('q.GustFractionMax=WildwoodStudio::ControlledGustFront::StrongFraction;',w)
  self.assertIn('StrongRequested()&&Scope(World,Authority)',n)
  self.assertIn('StudioControlledGustDetail',n)
  self.assertIn('STUDIO_CONTROLLED_GUST_STRENGTH',n)
 def fixture(self,strong,active):
  times=[100+.1*i for i in range(240)]
  front=[[F.envelope(14+8*k*F.UX,6+8*k*F.UY,t-100) if active else 0. for t in times] for k in range(3)]
  fraction=.8 if strong else .12
  owner=[[F.SPEED*(1+fraction*g) if active else 0. for g in row] for row in front]
  # Synthetic stationary open-water oracle only; actual native not claimed.
  proof={'corridor':{'start_m':[14.,6.]},'times_s':times,'gust':front,'owner_speed_ms':owner,'display_speed_ms':owner}
  log=f'STUDIO_CONTROLLED_GUST_FRONT_ARM seed={F.SEED} clock=100.000000 origin_m=0,0 direction=3,1 advection_ms={F.SPEED:.6f} length_m=12 width_m=48 active={int(active)} owner_input=1 flow_solved=0'
  if strong:log+='\nSTUDIO_CONTROLLED_GUST_STRENGTH seed=1300472347 fraction=0.800000 model=shared_living_air active='+str(int(active))+' owner_input=1'
  return log,proof
 def test_gentle_remains_distinct(self):
  l,p=self.fixture(False,True)
  self.assertEqual(F.verify(l,p,True)['max_input_error'],0.)
  with self.assertRaises(AssertionError):F.verify(l,p,True,strong=True)
 def test_real_strong_contract_and_calm(self):
  l,p=self.fixture(True,True)
  z=F.verify(l,p,True,strong=True)
  self.assertEqual(z['gust_fraction_max'],.8)
  self.assertTrue(all(5.6<v<5.8 for v in z['owner_peak_ms']))
  with self.assertRaises(AssertionError):F.verify(l,p,True)
  l,p=self.fixture(True,False)
  self.assertEqual(F.verify(l,p,False,strong=True)['owner_peak_ms'],[0.]*3)
 def test_reject_fake_or_weak_native(self):
  l,p=self.fixture(True,True);p['owner_speed_ms']=self.fixture(False,True)[1]['owner_speed_ms']
  with self.assertRaises(AssertionError):F.verify(l,p,True,strong=True)
  l,p=self.fixture(True,True);p['display_speed_ms']=self.fixture(False,True)[1]['display_speed_ms']
  with self.assertRaises(AssertionError):F.verify(l,p,True,strong=True)
  l,p=self.fixture(True,True);p["owner_speed_ms"][0][0]=5.7
  with self.assertRaises(AssertionError):F.verify(l,p,True,strong=True)
if __name__=='__main__':unittest.main()

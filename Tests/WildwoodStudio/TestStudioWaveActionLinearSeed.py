from pathlib import Path
import math,unittest
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class TestLinearSource(unittest.TestCase):
 def test_source_contract(self):
  s=(R/'StudioWaveActionLinearSeed.h').read_text(encoding='utf-8-sig');a=(R/'StudioWaveAction.h').read_text();p=(R/'StudioWaveActionPreview.h').read_text();n=(R/'StudioWaveActionPreviewNative.h').read_text()
  for t in ('80.*(RhoA/RhoW)*(RhoA/RhoW)/(G*G*K(I))','Along*Along*Along*Along','Omega(0),Pm=G/(28.*Ustar)','std::max(Pm,.5*High)','std::pow(Ratio,-4.)','DeltaK(Band(I))*(2.*Pi/Directions)*Omega(I)*(RhoW*G+Sigma*Q*Q)'):
   self.assertIn(t,s)
  for t in ('LinearSeedJ','ExponentialWindJ','const double Seed=A.SeedEnergyRate[Kx]*Dt;','const double Budget=Power*Dt'):
   self.assertIn(t,a)
  self.assertIn('SeedMode M=SeedMode::None',p);self.assertIn('SeedMatches(Fixed,At,Mode)',p);self.assertIn('auto Force=Previous',p)
  self.assertIn('StudioWaveActionLinearSeed',n);self.assertIn('-LinearSeed-',n);self.assertIn('renderer_bound=0 seed_source=%d',n)
 def test_published_action_density_to_si(self):
  g=9.80665;rho=998.;ra=1.2;l=[.078,.155,.29,.46,.68];ks=[2*math.pi/v for v in l];logs=list(map(math.log,ks))
  omega=lambda k:math.sqrt(g*k+.072/rho*k**3)
  def calc(u):
   total=0.
   for i,k in enumerate(ks):
    hi=logs[i]+.5*(logs[i]-logs[i+1]) if i==0 else .5*(logs[i-1]+logs[i])
    lo=logs[i]-.5*(logs[i-1]-logs[i]) if i==4 else .5*(logs[i]+logs[i+1])
    dk=math.exp(hi)-math.exp(lo);ff=min(max(g/(28*u),.5*omega(ks[0])),2*omega(ks[0]));rr=omega(k)/ff;f=math.exp(-rr**-4) if rr>=.5 else 0.
    # physically dimensional calculated source, not screenshot calibration.
    total+=80*(ra/rho)**2/g**2/k*u**4*f*dk*sum(max(0,math.cos(2*math.pi*(d+.5)/8))**4 for d in range(8))*2*math.pi/8*omega(k)*(rho*g+.072*k*k)
   return total
  a,b=calc(.13649262304377147),calc(.28202582206894344)
  self.assertTrue(.00016<a<.00017 and .0029<b<.0031 and b>a)
  self.assertLess(a,ra*.136492623**2*3.162);self.assertLess(b,ra*.282025822**2*5.692)
if __name__=='__main__':unittest.main()

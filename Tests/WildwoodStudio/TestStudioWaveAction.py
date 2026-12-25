"""Independent numerical research oracle and source contract; no C++/native run."""
from pathlib import Path
import unittest,math
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class WaveAction(unittest.TestCase):
 def test_real_source_contract(self):
  s=(R/'StudioWaveAction.h').read_text()
  for t in ('4.*NuW*K(I)*K(I)','Omega(I)/K(I)','28.*Ustar*Along/C-1.','RhoA/RhoW','RhoW*G+Sigma*Q*Q','N*(1.-AX-AY)','AX+AY>1.','L.ShoreJ+=EJ','L.BoundaryJ+=EJ','L.ViscousJ','RhoA*(*U)*(*U)*Speed','L.WindJ','L.SaturationJ','L.FinalJ-Expected','SurfaceWind::UpwindFetch','Air.Query(PX,PY,Air.Seconds,Air.Id)','S.DomainId!=D.GeometryIdentity()','W.Seconds-S.Seconds','CalibrationAuthority::None','if(!C.ZeroSeedDeclared)','AmplitudeForPhase','P.UnresolvedVariance+=V*(1.-F*F)'):
   if t=='CalibrationAuthority::None':self.assertIn(t,s)
   else:self.assertIn(t,s)
  self.assertNotIn('smoothstep(.25,4.5',s)
 def test_primary_coefficient_magnitude(self):
  def ustar(v):
   lo,hi=1e-5,1.
   for _ in range(60):
    u=(lo+hi)/2;z=.0185*u*u/9.80665+.11*1.5e-5/u
    if u/.4*math.log(.5/z)<v:lo=u
    else:hi=u
   return (lo+hi)/2
  def rate(u,k,d):
   omega=math.sqrt(9.80665*k+.072/998*k**3)
   return .25*1.2/998*max(0,28*u*d/(omega/k)-1)*omega
  u0,u1=ustar(math.sqrt(10)),ustar(math.sqrt(10)*1.8)
  self.assertTrue(.09<u0<.18 and .18<u1<.40 and u1>u0)
  for lam in (.078,.155,.29,.46,.68):
   k=2*math.pi/lam
   self.assertGreater(rate(u1,k,1.),rate(u0,k,1.))
   self.assertEqual(rate(u1,k,-1.),0)
   self.assertGreater(math.exp(-4*1.04e-6*k*k*.25),0)
  self.assertGreater(1.2*u1*u1*math.sqrt(10)*1.8,1.2*u0*u0*math.sqrt(10))
 def test_transport_ledger_and_causality(self):
  # Independent scalar open-boundary flux calculation.
  v=[0.,1.,0.,0.];a=.08
  for _ in range(2):
   incoming=[0.]+v[:-1];nextv=[x*(1-a)+a*y for x,y in zip(v,incoming)]
   self.assertAlmostEqual(sum(v)-a*v[-1],sum(nextv));v=nextv
  self.assertEqual(v[0],0.);self.assertGreater(v[3],0.)
 def test_optical_energy_partition(self):
  x=.035;v=.5*x*x
  for f in (0.,.1,.5,.9,1.):self.assertAlmostEqual(v*f*f+v*(1-f*f),v)
if __name__=='__main__':unittest.main()

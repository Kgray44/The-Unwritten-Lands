import unittest,sys,math,hashlib
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'Tools'))
from StudioInlandWaterPixelFootprint import box_transfer,pixel_transfer,witness,patch,extract_v5
from StudioInlandWaterLocalAirSpectrum import witness as v5
class PixelFootprint(unittest.TestCase):
 def test_exact_affine_pixel_integral(self):
  for ax,ay,phase in ((.48,0,.7),(.35,.22,1.1),(.25,-.38,2.4)):
   n=200;mean=sum(math.cos(phase+2*math.pi*(ax*((i+.5)/n-.5)+ay*((j+.5)/n-.5))) for i in range(n) for j in range(n))/(n*n)
   self.assertAlmostEqual(mean,math.cos(phase)*box_transfer(ax,ay),places=5)
  self.assertAlmostEqual(box_transfer(.48,0),math.sin(math.pi*.48)/(math.pi*.48),places=13)
 def test_anisotropic_primary_lobe_and_packet_guard(self):
  d=(1.,0.);lam=1.;spacing=4.
  self.assertAlmostEqual(pixel_transfer((.48,0),(0,.01),d,lam,spacing),box_transfer(.48,0),places=12)
  self.assertLess(pixel_transfer((.48,0),(.48,.01),d,lam,spacing),pixel_transfer((.48,0),(0,.01),d,lam,spacing))
  self.assertEqual(pixel_transfer((1.,0),(0,.01),d,lam,spacing),0.)
  self.assertEqual(pixel_transfer((.01,0),(0,4.),d,lam,spacing),0.)
  self.assertAlmostEqual(pixel_transfer((0,0),(0,0),d,lam,spacing),1.,places=12)
 def test_energy_conservation_and_physical_input(self):
  for p in ((1.,2.),(2.1,-.3),(-3.,5.)):
   for wind in ((0.,0.),(3.,1.),(4.,-1.)):
    a=v5(wind,7.5,p,fetch=8.,footprint=.03);baseline=a['unresolved_variance']+a['resolved_variance']
    for dx,dy in (((.001,0),(0,.001)),((.03,0),(0,.002)),((.06,.04),(-.02,.008)),((1.,0),(0,1.))):
     b=witness(wind,7.5,p,fetch=8.,pixel_dx=dx,pixel_dy=dy)
     self.assertAlmostEqual(b['unresolved_variance']+b['resolved_variance'],baseline,places=13)
     self.assertEqual(b['amplitude_bound_m'],a['amplitude_bound_m']);self.assertEqual(b['transport'],b['foam']);self.assertFalse(b['wave_solved'])
     self.assertGreaterEqual(b['unresolved_variance'],0.);self.assertGreaterEqual(b['resolved_variance'],0.)
  self.assertEqual(witness((3.,1.),7.5,fetch=0.)['slope'],(0.,0.))
 def test_actual_private_v5_exact_patch(self):
  p=Path(r'D:\UnwrittenLands\StudioWaterLocalAirSpectrumAuthor\Project\Content\UnwrittenLands\Environment\M_WildwoodStudioInlandWaterLocalAirSpectrum.uasset')
  source=extract_v5(p);out=patch(source)
  self.assertNotEqual(source,out);self.assertIn('studioResolved*studioResolved',out);self.assertIn('studioRough=pow',out)
  self.assertEqual(out.count('studioPixelDx=ddx(p)'),1);self.assertNotIn('1.-smoothstep(.16,.48,max(studioFoot/studioLam,studioAcross/studioSpacing))',out)
  with self.assertRaises(ValueError):patch(source+' ')
if __name__=='__main__':unittest.main()

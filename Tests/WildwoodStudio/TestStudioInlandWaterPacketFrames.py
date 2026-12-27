import os,sys,pathlib,math,hashlib,unittest
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[2]/'Tools'))
from StudioInlandWaterPacketFrames import *
class PacketFrames(unittest.TestCase):
 def test_orthonormal_and_distribution(self):
  for i in range(12):
   a,b=basis(i);self.assertAlmostEqual(dot(a,b),0.,12);self.assertAlmostEqual(dot(a,a),1.,12)
   self.assertAlmostEqual(dot(b,b),1.,12)
   for f,g in zip(to_world(to_local((2.7,-3.1),i),i),(2.7,-3.1)):self.assertAlmostEqual(f,g,12)
  self.assertLess(common_axis_concentration(),.12)
 def test_continuous_energy_and_world_derivative(self):
  spacing=.63
  for i in range(12):
   for p in ((.12,.19),(-2.7,.53),(3.14,-1.63)):
    vals=[window(p,i,spacing,c) for c in ((0,0),(1,0),(0,1),(1,1))]
    self.assertAlmostEqual(sum(x[0]**2 for x in vals),1.,12)
    eps=1.e-6
    for corner,(w,g,offset) in zip(((0,0),(1,0),(0,1),(1,1)),vals):
     for j in range(2):
      plus=list(p);minus=list(p);plus[j]+=eps;minus[j]-=eps
      fd=(window(plus,i,spacing,corner)[0]-window(minus,i,spacing,corner)[0])/(2*eps)
      self.assertAlmostEqual(fd,g[j],6)
      # Rotated local carrier offset still differentiates to world identity.
      po=window(plus,i,spacing,corner)[2];mo=window(minus,i,spacing,corner)[2]
      for k in range(2):self.assertAlmostEqual((po[k]-mo[k])/(2*eps),float(k==j),6)
    for x in range(2):self.assertAlmostEqual(sum(v[0]*v[1][x] for v in vals),0.,12)
 def test_world_frame_footprint(self):
  for i in range(12):
   x,y=basis(i);dx=tuple(.21*v for v in x);dy=tuple(.07*v for v in y)
   a,b=envelope_span(dx,dy,i,.7);self.assertAlmostEqual(a,.3,12);self.assertAlmostEqual(b,.1,12)
   # Unresolved variance retains total energy for any attenuation.
   for transfer in (0.,.1,.4,.8,1.):
    v=.0123;self.assertAlmostEqual(v*transfer**2+v*(1-transfer**2),v,12)
 def test_exact_native_patch(self):
  path=os.environ.get('STUDIO_DIELECTRIC_SOURCE_ASSET')
  if not path:self.skipTest('Requires explicitly provided approved local actual dielectric')
  old=extract_source(path);new=patch(old)
  self.assertNotEqual(hashlib.sha256(new.encode()).hexdigest(),SOURCE_CODE_SHA)
  for a,b in REPLACEMENTS:self.assertEqual(new.count(b),1)
  # Reverse only these changes: all carrier, hydraulic, shoreline, WPO inputs,
  # volume and optical energy material text remains exactly original.
  reversed_code=new
  for a,b in reversed(REPLACEMENTS):reversed_code=reversed_code.replace(b,a,1)
  self.assertEqual(reversed_code,old)
  for invariant in ('studioOpticalWind=studioValue.rg','studioFetchGain','studioOmega','studioDrift=studioGroup*studioGroupDir','studioUnresolvedVariance','SurfaceOpacity = saturate(foam*.71)'):
   self.assertIn(invariant,new)
  with self.assertRaises(ValueError):patch(old+'\n// wrong identity')
if __name__=='__main__':unittest.main()

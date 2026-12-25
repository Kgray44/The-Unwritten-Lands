import unittest
from ReviewWoodSections import cross_section
def prism(x0=0,y0=0,half=20,z0=0,z1=100):
 p=[(x0-half,y0-half),(x0+half,y0-half),(x0+half,y0+half),(x0-half,y0+half)]
 out=[]
 for a,b in zip(p,p[1:]+p[:1]):
  q=(*a,z0);r=(*b,z0);s=(*b,z1);t=(*a,z1)
  out.extend([('wood',(q,r,s)),('wood',(q,s,t))])
 return out
class NativeCrossSectionMath(unittest.TestCase):
 def test_closed_contour(self):
  r=cross_section(prism(),.503,0.)
  self.assertEqual(r['actual_closed_loops'],1);self.assertAlmostEqual(r['min_bark_radius_m'],.2);self.assertAlmostEqual(r['max_bark_radius_m'],.2*2**.5);self.assertAlmostEqual(r['axis_error_m'],0.)
 def test_detect_offset(self):
  r=cross_section(prism(5,0),.503,0.);self.assertAlmostEqual(r['axis_error_m'],.05)
 def test_separate_loop(self):self.assertEqual(cross_section(prism()+prism(100,0),.503,0.)['actual_closed_loops'],2)
 def test_reject_open(self):
  with self.assertRaises(ValueError):cross_section(prism()[:-1],.503,0.)
 def test_reject_duplicate(self):
  with self.assertRaises(ValueError):cross_section(prism()+prism(),.503,0.)
 def test_reject_missing_axis(self):
  with self.assertRaises(ValueError):cross_section(prism(100,0),.503,0.)
 def test_reject_coplanar(self):
  with self.assertRaises(ValueError):cross_section(prism(z0=50,z1=100),.5,0.)
class NativeSourceContract(unittest.TestCase):
 def test_real_source_geometry(self):
  from pathlib import Path
  root=Path(__file__).parent/'Source/PveOpticalProof/Private'
  q=(root/'PveWoodCrossSectionAudit.cpp').read_text()
  for k in ('GetMeshDescription(0)','GetTriangleVertices(Id)','GetTrianglePolygonGroup(Id)','GetPolygonGroupMaterialSlotNames','GetCachedNaniteAssemblyReferences','Node->Transform.TransformPosition','Bind[I.BoneIndex].TransformPosition(P)','MaterialRemap','actual_triangles=1','asset_mutation=0','retained=%lld','nested assembly not supported'):
   self.assertIn(k,q)
  for bad in ('SavePackage','RegenerateMeshBoneDataIfNeeded','MakeSpecimen','GetSocketLocation','DuplicateObject'):self.assertNotIn(bad,q)
  main=(root/'PveOpticalGameMode.cpp').read_text();self.assertIn('PveWoodCrossSectionAudit',main);self.assertIn('End(11,*Error)',main)
if __name__=='__main__':unittest.main()

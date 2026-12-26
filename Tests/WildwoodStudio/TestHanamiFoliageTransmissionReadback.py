import pathlib,sys,unittest,numpy as np
R=pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0,str(R/'Tools/Verdant/Studio'))
from ReviewStudioHanamiFoliageTransmission import decode,metric
class FoliageTransmission(unittest.TestCase):
 def test_packing_and_model_filter(self):
  b=np.array([[[0,0,0,166],[0,0,0,1],[0,0,0,6]]],dtype=np.uint8)
  d=np.array([[[64,128,255,127],[255,255,255,255],[255,255,255,255]]],dtype=np.uint8)
  mask,sss,opacity=decode(b,d,np.array([[.3,.2,0.]]))
  self.assertEqual(mask.tolist(),[[True,False,False]])
  np.testing.assert_allclose(sss[0,0],np.array([255,128,64])**2/255.**2)
  q=metric(mask,sss,opacity);self.assertEqual(q['model6_pixels'],1);self.assertFalse(q['leaf_spectral_transmittance_measured'])
 def test_scope_and_native_format(self):
  c=(R/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text(encoding='utf8')
  f=(R/'Source/UnwrittenLands/Radiance/HanamiTerrainRawRender.h').read_text(encoding='utf8')
  self.assertIn('Expected==0&&Region==0&&WildwoodStudio::HanamiPreview02ArtOverhaul()',c)
  self.assertIn('R.IncludeTransmission?6:5',f)
  self.assertIn('(*T)->GBufferDTexture',f)
  self.assertIn('D.Format!=int32(PF_B8G8R8A8)||D.SRGB',c)
  self.assertIn('same_primary_family=1 decoded=0 material_response_pending=1',c)
if __name__=='__main__':unittest.main()

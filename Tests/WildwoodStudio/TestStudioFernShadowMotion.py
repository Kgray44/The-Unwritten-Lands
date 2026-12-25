import unittest,sys
from pathlib import Path
r=Path(__file__).resolve().parents[2];w=r/'Source/UnwrittenLands/WildwoodStudio';ui=(r/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text();h=(w/'StudioSSSTrial.h').read_text();light=(w/'StudioLightingStudy.cpp').read_text();raster=(r/'Source/UnwrittenLands/Radiance/Raster.cpp').read_text();sys.path.insert(0,str(r/'Tools/Verdant/Studio'))
from StudioFernTransmissionEvidence import validate_motion_buffer_frame
class FernBuffer(unittest.TestCase):
 def test_scope(self):
  for s in ('StudioFernMotionBuffer','FernMotionBufferAdmission.txt','e5bc2a21e5aab6dda4ce6d0d11ef3eebe1b563870e873b1f3f9501069647ff3a','a5d26a039f072fd9bd5a79fd555f6c051ee1b2bd1866b1b9d496b5d4fc135d39','TEXT("BaseColor")','TEXT("ShadingModel")'):self.assertIn(s,h)
  self.assertIn('FernBufferRequested&&!FernMotion',h);self.assertIn('StudioFernMotionBuffer',(w/'StudioRoute.h').read_text())
 def test_real_view_scope_and_completion(self):
  for s in ('FernMotionBufferPrepared','CurrentBuffer==FName(*FernMotionBuffer)','FernMotionBufferView','SSSTrial::FernCandidate(SSSArm)'):self.assertIn(s,ui+light)
  self.assertIn('StudioFernMotionBuffer=',raster)
  a=ui.index('if(!FernMotionPendingShot.IsEmpty())');b=ui.index('if(!TransmissionPendingShot.IsEmpty())',a);part=ui[a:b];self.assertLess(part.index('STUDIO_FERN_MOTION_BUFFER_COMPLETE'),part.index('RestoreFernMotionBuffer()'));self.assertIn('GFrameCounter-FernMotionRequestFrame<4',part)
 def test_frame(self):
  shot={'frame':'100','eye_cm':'1,2,3','rotation':'0,0,0'};done={'request_frame':'100','complete_frame':'104','visual':'1','selector':'BaseColor','bytes':'5000'};family=[{'frame':'101','visual':'1','buffer':'BaseColor','fixed':'1','ev':'-4.614979','eye':'1,2,3','aim':'1,0,0'}]
  validate_motion_buffer_frame(shot,done,'BaseColor',5000,family)
  for k,v in [('visual','0'),('selector','Lit'),('complete_frame','103'),('bytes','2')]:
   with self.assertRaises(AssertionError):validate_motion_buffer_frame(shot,dict(done,**{k:v}),'BaseColor',5000,family)
  with self.assertRaises(AssertionError):validate_motion_buffer_frame(shot,done,'BaseColor',5000,[dict(family[0],frame='99')])
if __name__=='__main__':unittest.main()

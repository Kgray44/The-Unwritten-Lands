import unittest,sys
from pathlib import Path
from PIL import Image
r=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(r/'Tools/Verdant/Studio'))
from StudioGroundTransmissionMacroEvidence import validate_capture_completion,validate_world_normal_pixels
ui=(r/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
class GroundCaptureCompletion(unittest.TestCase):
 def test_native_hold_until_file_and_then_restore(self):
  self.assertIn('if(!TransmissionPendingShot.IsEmpty())',ui)
  self.assertIn('GFrameCounter<=TransmissionRequestFrame',ui)
  self.assertIn('ActualBytes!=TransmissionPendingBytes',ui)
  self.assertIn('STUDIO_GROUND_TRANSMISSION_CAPTURE_COMPLETE',ui)
  start=ui.index('if(!TransmissionPendingShot.IsEmpty())');end=ui.index('if(GroundTransmission&&!TransmissionPrepared)',start)
  body=ui[start:end];self.assertLess(body.index('STUDIO_GROUND_TRANSMISSION_CAPTURE_COMPLETE'),body.index('RestoreTransmissionView()'))
  after=ui[ui.index('if(!SelectedNative(true)||!Capture(CurrentCapture,0,Pixel))'):]
  self.assertNotIn('RestoreTransmissionView()',after[:after.index('if(!Capture(MotionNames')])
 def test_exact_completion(self):
  q={'target':'ForestFern','buffer':'WorldNormal','id':'f00','request_frame':'100','complete_frame':'104','actual_view':'1','bytes':'10000','visual':'1','selector':'WorldNormal'}
  render=[{'frame':'100'}]
  validate_capture_completion(q,'ForestFern','WorldNormal','f00',100,10000,render)
  for key,v in [('complete_frame','100'),('visual','0'),('selector','Lit'),('bytes','9999'),('request_frame','99')]:
   with self.assertRaises(AssertionError):validate_capture_completion(dict(q,**{key:v}),'ForestFern','WorldNormal','f00',100,10000,render)
  with self.assertRaises(AssertionError):validate_capture_completion(q,'ForestFern','WorldNormal','f00',100,10000,[{'frame':'99'}])
 def test_reject_lit_duplicate(self):
  lit=Image.new('RGB',(40,40),(65,85,30));normal=Image.new('RGB',(40,40),(128,128,245))
  validate_world_normal_pixels(lit,normal)
  with self.assertRaises(AssertionError):validate_world_normal_pixels(lit,lit)
if __name__=='__main__':unittest.main()


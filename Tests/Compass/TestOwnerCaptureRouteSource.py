from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
class CaptureRoute(unittest.TestCase):
 def test_no_native_test_override(self):
  s=(ROOT/'Source/UnwrittenLands/UI/WayfinderCompassReview.cpp').read_text(encoding='utf8')
  for t in ('CompassWindowedPreviewReview','RenderOffscreen','Windowed','Display calibration / recovery','ReviewDisplayObservation()','GetLastConfirmedScreenResolution()','Now<ReviewDisplayDeadline','FieldVideo::Previewing()','Go(TEXT("Keep changes"))'):
   self.assertIn(t,s)
  tail=s.split('case 119:',1)[1]
  for x in ('RequestResolutionChange','ConfirmVideoMode','SetFullscreenMode','SetScreenResolution','FieldVideo::Present','SetFocus','SimulateFocus'):
   self.assertNotIn(x,tail)
  self.assertIn('physical_focus_loss=NOT_RUN hdr=NOT_RUN',tail)
  self.assertIn('actual_windowed_unchanged=1',tail)
if __name__=='__main__':unittest.main()

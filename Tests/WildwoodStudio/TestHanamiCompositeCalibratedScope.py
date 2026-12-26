import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
N=(R/"StudioHanamiPreview02Native.cpp").read_text()
H=(R/"StudioHanamiPreview02Native.h").read_text()
class CompositeCalibrated(unittest.TestCase):
 def test_admission(self):
  s=N[N.index("if(CompositeCalibrated!=CompactCalibratedNamed"):N.index("composite_calibrated_exact_scope")]
  for k in ("CompactInletProfile","studiolightingreadback","studiohanamipreview02photometric","studiohanamipreview02solarspectrum","studiohanamipreview02opticaltriage","studiohanamipreview02mappedwave"): self.assertIn(k,s)
  self.assertIn("InletMeadowRich-Calibrated-EyePair-SwardFollow-r01",N)
  self.assertIn("calibrated=1 actual_lease_required=1 attribution=0 same_camera_claim=0 owner=0 release=0",N)
 def test_actual_lease_and_owner(self):
  s=H[H.index("inline int32 HanamiPreview02PhotometricArm()"):H.index("inline float HanamiPreview02ReferenceEV()")]
  self.assertIn("!HanamiPreview02Scope()||!FApp::IsUnattended()",s)
  self.assertIn('TEXT("StudioHanamiPreview02CompositeCalibrated")))return 2',s)
  self.assertIn("PhotometricNormalizedFixedEV=9.25769588f",H)
if __name__=="__main__": unittest.main()

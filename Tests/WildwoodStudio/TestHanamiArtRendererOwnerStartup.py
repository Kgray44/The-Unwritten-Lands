"""Static regression for Art fixture startup owner ordering (no native claim)."""
from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class ArtRendererOwnerStartup(unittest.TestCase):
 def test_typed_exact_art_only_before_lease(self):
  s=(R/'WildwoodStudio/StudioLightingStudy.cpp').read_text(encoding='utf8')
  b=s.split('bool FStudioReferenceKey::Begin(',1)[1]
  self.assertEqual(b.count('FieldVideo::Start();'),1)
  start=b.index('FieldVideo::Start();')
  self.assertLess(b.index('if(HanamiPreview02ArtOverhaul())'),start)
  self.assertIn('!HanamiPreview02Scope()||!Diagnostic||!LocalPlayable||Owner04Live||!HanamiPreview02GroupedScope()||HanamiPreview02PhotometricArm()!=2',b[:start])
  self.assertIn('Reviewed05=HanamiPreview05Owner()&&HanamiAttendedPreviewEnabled(&World)',b[:start])
  self.assertIn('!LocalPlayable||Diagnostic||!Owner04Live||FApp::IsUnattended()||HanamiPreview02GroupedScope()',b[:start])
  self.assertIn('owner05=%d',b)
  self.assertLess(start,b.index('WorldOwner=&World'))
  self.assertLess(start,b.index('PhotometricLease={this'))
  pre=b[start:b.index('WorldOwner=&World')]
  for key in ('r.RayTracing.Enable','r.RayTracing.Shadows.Supported','r.Lumen.HardwareRayTracing','r.Lumen.HardwareRayTracing.LightingMode','FieldVideo::Capable()','FieldVideo::Running()','FieldVideo::Quality().Hardware','FieldVideo::Quality().Lumen'):
   self.assertIn(key,pre)
  self.assertNotIn('SetWithCurrentPriority',pre)
  self.assertNotIn('->Set(',pre)
 def test_existing_idempotent_owner_and_actual_art_lease(self):
  f=(R/'UI/FieldVideo.cpp').read_text(encoding='utf8').split('void Start()',1)[1]
  self.assertIn('static bool Started=false;',f)
  self.assertIn('if (Started ||',f)
  self.assertIn('Store(Live,false)',f)
  self.assertIn('Apply(Live)',f)
  b=(R/'WildwoodStudio/StudioLightingStudy.cpp').read_text(encoding='utf8')
  self.assertIn('STUDIO_HANAMI_ART_TRANSPORT_PRECONDITIONS',b)
  self.assertIn('Sun->SetCastRaytracedShadows(ECastRayTracedShadow::Enabled)',b)
  self.assertIn('if(!ArtTransportOwned(Sun,Fog,Atm)){End(B);return false;}',b)
  self.assertIn('STUDIO_HANAMI_ART_TRANSPORT_RELEASE owned=%d restored=%d',b)
if __name__=='__main__':unittest.main()

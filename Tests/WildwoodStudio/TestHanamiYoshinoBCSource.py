import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class TestYoshinoBC(unittest.TestCase):
 def test_default_off_and_sources(self):
  p=(R/'ForestArt.h').read_text(encoding='utf8');n=(R/'ForestArtNative.cpp').read_text(encoding='utf8');route=(R/'StudioRoute.h').read_text(encoding='utf8')
  self.assertIn('bool YoshinoBC=false',p)
  self.assertIn('StudioHanamiYoshinoBCPrivate.h',n);self.assertIn('ApprovedOpticalAndTestFloor',n)
  self.assertIn('P.OriginalVisualRole=Old.Kind',p);self.assertIn('role==Role::AspenYoung',p);self.assertIn('SignatureDistrictInterior<.50',p)
  self.assertIn('BC actual native bark terrain contact tolerance',n);self.assertIn('YoshinoBC::Rotated(BC,P.Yaw',n)
  self.assertIn('HanamiBCRequested()&&!HanamiBCScope()',route);self.assertIn('-BCGrowth-',route)
  self.assertIn('HanamiAttendedPreviewRequested()',route[route.index('inline bool HanamiBCScope()'):route.index('// V8 is only')])
 def test_no_variant_d(self):
  p=(R/'YoshinoBCPhysical.h').read_text(encoding='utf8')
  self.assertIn('return V==B||V==C;',p);self.assertIn('RadiusM>=.04',p)
 def test_separate_new_native_scope_and_names(self):
  route=(R/'StudioRoute.h').read_text(encoding='utf8');scope=route[route.index('inline bool HanamiBCScope()'):route.index('// V8 is only')]
  for x in ('StudioHanamiCloverSiteSurvey','StudioHanamiCloverKnownSite','StudioHanamiDecorativeCloverPocketTrial','StudioHanamiPhysicalMesoRelief','StudioHanamiPhysicalGroundRelief','StudioOpenFieldOnly','StudioHanamiOpenMeadowWalk','StudioHanamiMappedPigment','StudioHanamiMeadowSurface'):
   self.assertIn(x,scope)
  self.assertIn('FParse::Value(Args,*(FString(Flag)+TEXT("=")),Value)',scope)
  native=(R/'ForestArtNative.cpp').read_text(encoding='utf8')
  self.assertIn('const auto* BarkContacts=P.Variant==YoshinoBC::B',native)
  self.assertNotIn('const auto* Contact=P.Variant==YoshinoBC::B',native)
if __name__=='__main__':unittest.main()

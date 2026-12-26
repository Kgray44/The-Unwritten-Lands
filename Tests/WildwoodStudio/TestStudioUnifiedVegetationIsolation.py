import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
S=(R/'StudioRoute.h').read_text(encoding='utf8');F=(R/'ForestArtNative.cpp').read_text(encoding='utf8');P=(R/'ForestArt.h').read_text(encoding='utf8')
class Isolation(unittest.TestCase):
 def test_all_new_flags_rejected_by_owner_preview_before_v2(self):
  block=S[S.index('inline bool LocalPreviewCommandScope()'):]
  fragment=block[:block.index('if(ReviewedV2Requested())')]
  for token in ('StudioYoungGrowthTrial','StudioHanamiUnderstoryGuildTrial','StudioHanamiBeachRoseTrial','StudioHanamiFrameAttribution','StudioHanamiMappedPigment','StudioHanamiCanonicalEye','StudioHanamiDecorativeCloverPocketTrial'):self.assertIn(token,fragment)
  self.assertIn('FParse::Value(NewArgs',fragment)
 def test_canonical_scope_requires_real_private_route(self):
  fragment=S[S.index("inline bool ProjectEnabled"):S.index("FString GuildValue;")]
  for token in ("!CanonicalDiagnostic","StudioHanamiWalk","StudioHanamiPrimaryDepth","StudioHanamiAsyncLongWalk","-CanonicalEye-","-MappedPigment-","ReviewedV2Requested()","HanamiAttendedPreviewRequested()"):self.assertIn(token,fragment)
 def test_clover_and_mapped_pigment_are_independent_arms(self):
  self.assertIn("if(MappedDiagnostic&&(HanamiCloverPocketRequested()",S)
  self.assertIn("HanamiCloverPocketRequested()&&!HanamiCloverPocketScope()",S)
 def test_wind_cardinality_and_independent_admission(self):
  self.assertIn('!AdmitBeachRose(Measured,Error,Wind)',F);self.assertIn('!YoungGrowthNative::Admit(Wind,Error)',F)
  self.assertIn('Assets.Num()!=Expected+YoungGrowthNative::AssetCount()',F)
  self.assertIn('ReservedSignatureConflict(P,Signature,Spacing',P)
  self.assertEqual(S.count('FString GuildValue;'),1)
  self.assertEqual(S.count('FString RoseValue;'),1)
if __name__=='__main__':unittest.main()

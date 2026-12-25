import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]
W=R/'Source/UnwrittenLands/WildwoodStudio'
class PopulationAdmission(unittest.TestCase):
 def test_native_proposal_requires_per_variant_proof(self):
  s=(W/'HanamiThe8GroundNative.h').read_text()
  self.assertIn('const VerifiedEvidence& Evidence',s)
  self.assertIn('BindVerified(Evidence)',s)
  self.assertIn('ReadNearestSeat',s)
  self.assertIn('SeatChild(Parent,Child)',s)
  self.assertNotIn('AddInstance(',s)
 def test_exact_native_carpet_is_finite_and_not_rendered(self):
  s=(W/'HanamiThe8PopulationAdmission.h').read_text()
  for token in ('CarpetComponentCandidates{37,31,29}','BiologicalPetalCount==CarpetComponentCandidates','ActualMotionOrContact','alreadyRepresented','token.PlayerContact','point.ActualTerrainSupport','std::adjacent_find','CarpetCoincidenceMaxM=.004'):
   self.assertIn(token,s)
  self.assertIn('ExistingTokens',s)
  self.assertNotIn('AddInstance(',s)
  self.assertNotIn('RemoveInstance(',s)
if __name__=='__main__': unittest.main()

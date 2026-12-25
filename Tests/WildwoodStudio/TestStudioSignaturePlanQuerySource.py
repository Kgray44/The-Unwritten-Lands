import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]
P=(R/'Source/UnwrittenLands/WildwoodStudio/ForestArt.h').read_text(encoding='utf8')
C=(R/'Tests/WildwoodStudio/StudioSignaturePlanQuery.cpp').read_text(encoding='utf-8-sig')
class SignatureQuery(unittest.TestCase):
 def test_exact_local_short_circuit(self):
  H=P[P.index('template<class Sampler> bool ReservedSignatureConflict'):P.index('template<class Sampler,class Clear=NoExtraClearance> TilePlan PlanTile')]
  self.assertLess(H.index('PhysicalConflict(P,Q)'),H.index('Distance<Spacing'))
  self.assertLess(H.index('Distance<5.3'),H.index('sample(P.X,P.Y)'))
  self.assertEqual(H.count('sample(P.X,P.Y)'),1)
  self.assertIn('if(!IntentKnown){HighIntent=sample(P.X,P.Y).Biome.SignatureGroveIntent>.65;IntentKnown=true;}',H)
  self.assertNotIn('static ',H);self.assertNotIn('mutable ',H)
  self.assertIn('std::erase_if(crowns,[&](const Placement& P){return ReservedSignatureConflict(P,Signature,Spacing,metrics->YoshinoConnectedGroves,sample);});',P)
 def test_strict_reference_fixture(self):
  for t in ('assert(Baseline==Optimized)','Scenarios==512','5.3','650001','Before/4'):
   self.assertIn(t,C)
  self.assertIn('ConnectedGroves&&sample(P.X,P.Y).Biome.SignatureGroveIntent>.65&&std::hypot(P.X-Q.X,P.Y-Q.Y)<5.3',C)
if __name__=='__main__': unittest.main()

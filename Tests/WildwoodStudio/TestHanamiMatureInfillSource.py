from pathlib import Path
import unittest
S=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class TestMatureInfill(unittest.TestCase):
 def test_rule(self):
  x=(S/'HanamiMatureInfill.h').read_text(encoding='utf8');
  for y in ['TileCap=4','CellM=8.','MinSpacingM=4.4','s.Biome.Conifer','s.Biome.Pioneer','s.Biome.SignatureGroveIntent>.35','s.DrainageDistanceM<1.9','s.Wet||s.Channel']:self.assertIn(y,x)
 def test_planner(self):
  x=(S/'ForestArt.h').read_text(encoding='utf8');
  for y in ['farOnly&&geological&&mapped&&metrics->HanamiMatureInfill','InfillProposals.empty()','P.MatureInfill=true','PhysicalConflict(P,C)','PhysicalConflict(P,Q)','F::MaxSeatResidualM','if(Infill&&farOnly)','Q.Interaction==Contact::Obstacle||Q.Interaction==Contact::Trunk']:self.assertIn(y,x)
 def test_native(self):
  x=(S/'ForestArtNative.cpp').read_text(encoding='utf8');
  for y in ['HanamiPreview02MatureInfillCandidate()','ActualMatureInfill!=Plan.MatureInfillAccepted','STUDIO_HANAMI_MATURE_INFILL_INSTANCE','root_ring=8','canonical_proxy_query=1','Trunk->LineTraceComponent','shared_gpu_provider=1']:self.assertIn(y,x)
 def test_scope(self):
  x=(S/'StudioHanamiPreview02Native.cpp').read_text(encoding='utf8');self.assertIn('MatureInfillValue=bFixtureProfile',x);self.assertIn('mature_infill_scope',x);self.assertIn('-MatureInfill-',x)
  y=(S/'StudioWorld.cpp').read_text(encoding='utf8');self.assertIn('P.Kind==Role::OakCohort||P.MatureInfill',y)
if __name__=='__main__':unittest.main()

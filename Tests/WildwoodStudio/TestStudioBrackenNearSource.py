from pathlib import Path
import unittest
S=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class TestBrackenNear(unittest.TestCase):
 def test_scope(self):
  x=(S/'StudioRoute.h').read_text();self.assertIn('Coverage-BrackenNear-',x);self.assertIn('BrackenNearRequested()&&!BrackenNearScope()',x);self.assertIn('StudioBrackenNearTrial=',x)
 def test_native(self):
  x=(S/'StudioBrackenNearNative.h').read_text();
  for t in ['StudioBrackenNearReceipt.json','NoCollision','ContainsNaN','MeshBoneData.Num()','GetInstanceTransform','IsNaniteMesh','GetTransformProvider()!=Provider','LineTraceComponent','SetCanEverAffectNavigation(false)','Supports[I]','NativeHeight','Missing private progressive Bracken motion'] : self.assertIn(t,x)
 def test_world(self):
  x=(S/'StudioWorld.cpp').read_text();self.assertIn('!Canopy&&WildwoodStudio::BrackenNearScope()',x);self.assertIn('P.Id==Q.Original.Id&&P.Kind==Role::Fern',x);self.assertIn('BrackenNearNative::Admit',x);self.assertIn('BrackenNearNative::Register',x);self.assertIn('BrackenNear::FitsOriginalFernEnvelope(P,*D,E)&&ClearStudioArt(Run,P)',x);self.assertIn('STUDIO_BRACKEN_ELIGIBILITY',x);self.assertIn('BrackenEvidence.ActualSupport',x)
 def test_visible_pilot(self):
  x=(S/'StudioBrackenNearPlan.h').read_text();c=(S/'BotanicalFamilyHabitat.h').read_text();self.assertIn('VisiblePilotQualified',x);self.assertIn('canonical.Variant==1||canonical.Variant==3',x);self.assertIn('f.EnvelopeRadiusM<=.75',x);self.assertIn('c.VisibleMotion==Motion::ProgressiveFrond&&c.NoCollisionNoNav',c);self.assertIn('BreezeRigidResidualMinPx',x)
 def test_portable(self):
  x=(S/'StudioBrackenNearPlan.h').read_text();
  for t in ['p.Kind==Role::Fern','p.Interaction==Contact::Rooted','p.Group==Assembly::FernBed','roots.size()/4','f.Certificate.RootReserve>p->HeelRadiusM','BotanicalFamily::Habitat','support(row,f)','FitsOriginalFernEnvelope','std::abs(project(q))>support+1.e-9','for(unsigned i=0;i<8;++i)']: self.assertIn(t,x)
if __name__=='__main__':unittest.main()

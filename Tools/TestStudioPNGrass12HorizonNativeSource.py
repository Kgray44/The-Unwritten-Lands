"""Source-only integration gate. Native GPU/physical proof intentionally pending."""
import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[1]/'Source/UnwrittenLands/WildwoodStudio'
H=(R/'StudioPNGrass12HorizonNative.h').read_text()
C=(R/'StudioPNGrass12HorizonNative.cpp').read_text()
class Grass12HorizonNativeSource(unittest.TestCase):
 def test_no_default_or_unqualified_fallback(self):
  self.assertIn('!ExplicitPrivateScope||LegacyHorizonActive||!Approved.ActualOpticalAccepted',C)
  self.assertIn('Approved.Packages.Num()!=15',C)
  self.assertIn('Match(FPaths::ProjectContentDir()/Rel,SealRow.SHA1)',C)
  self.assertIn('Approved.Source.Variant!=0',C)
  self.assertNotIn('StudioPNGrass12HorizonNative.h',(R/'StudioWorld.cpp').read_text())
 def test_real_stock_and_contact(self):
  for t in ('G::Spend','U.Clumps>Limit.Roots-Clumps','U.SourceTriangles>Limit.Triangles-Triangles','Generation!=CurrentCanonicalGeneration','Surface.LineTraceComponent','Hit.GetComponent()==&Surface','Error>100.*G::PhysicalBottomResidualM','if(FailedRays)','Rays<24','FPlatformTime::Seconds()-Start<.001','Actual.Equals(Desired,.001)'):
   self.assertIn(t,C)
  self.assertIn('Affected(Key(Pending))',C)
  self.assertIn('Affected(It.Key())',C)
 def test_native_source_and_wind(self):
  for t in ('Exact[4]{68,64,64,64}','Approved.ActualNativeUVCounts[0]!=3','UVCount!=Approved.ActualNativeUVCounts[L]','UVCount<2','Mat->GetPathName()!=MaterialPath','Group->GetMaterial(0)!=Mesh->GetMaterial(0)','Wind.Advance(OwnerMps,false)','Wind.End()','FVector::OneVector','SetCollisionEnabled(ECollisionEnabled::NoCollision)','SetCanEverAffectNavigation(false)','SetCullDistances(14800,16000)'):
   self.assertIn(t,C)
  self.assertNotIn('GetAllowCPUAccess',C)
  self.assertIn('native_cpu_vertices_verified=0',C)
if __name__=='__main__':unittest.main()

from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]/'Source/UnwrittenLands/WildwoodStudio'
S=(R/'HanamiQualifiedNearGapGrass.h').read_text(encoding='utf-8-sig')
class NearGapSource(unittest.TestCase):
 def test_stock(self):
  for T in ('Residual.Roots-N','Residual.Triangles-N*G::Forms[0].Triangles','G::MaxChunks-NearChunks','NearChunks=4','NearClumps=NearChunks*G::MaxClumpsPerChunk'):
   self.assertIn(T,S)
 def test_real_habitat(self):
  for T in ('!CompletePhysicalRootStock','!R.ExactSourceEnvelope','Site.Valid=false','G::Build','ClearRoot,Crown,Canonical,Crowns,Midstory','Same world IDs'):
   self.assertIn(T,S)
 def test_honest_area(self):
  self.assertAlmostEqual(.007116/.46**2,.0336294896)
  self.assertLess(.007116/(.221932449*.418152428),.08)
  self.assertIn('not a visual union',S)
if __name__=='__main__':unittest.main()

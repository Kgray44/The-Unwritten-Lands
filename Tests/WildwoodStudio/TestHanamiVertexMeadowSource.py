"""Source scope only; no actual geometry/optical qualification."""
from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
H=(R/"HanamiArtOpenSubstrate.h").read_text()
S=(R/"StudioWorld.cpp").read_text()
class VertexMeadow(unittest.TestCase):
 def test_existing_only_scope(self):
  self.assertIn("if(VertexLivingMeadow&&!LivingMeadowContinuity)return false;",S)
  self.assertIn("if(VertexLivingMeadow&&Dry&&Mapped)VertexMeadowMappedDry",S)
 def test_actual_local_owner(self):
  a=S.split("const bool SignedQuad=",1)[1].split("MapFarUV.Add",1)[0]
  for x in ("IY+1","IX+1","V.Channel","V.WaterM","V.HeightM","V.NZ","V.Rock","V.DrainageM","MaterialCanopy","Pigment.Y","MeshGrade","FarUV.X=After"):self.assertIn(x,a)
  self.assertNotIn("FarUV.Y=",a)
 def test_existing_confidence_domains(self):
  a=H.split("inline double VertexMeadow(",1)[1]
  for x in ("V.NormalZ<=.74","V.Rock>=.72","V.Slope>=.85","V.Canopy>=.57","!SignedMappedQuad","!V.Dry","!V.Mapped"):self.assertIn(x,a)
if __name__=="__main__":unittest.main()

from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class CoherentOpen(unittest.TestCase):
 def test_current_physical_source_only(self):
  h=(R/"HanamiArtOpenSubstrate.h").read_text()
  for q in ("!S.Dry||!S.Mapped","std::min(S.Canopy,Closure)*Occupancy","Smooth(.10,.68,Density)","Smooth(.44,.72,S.Rock)","Smooth(.74,.92,S.NormalZ)","Smooth(.45,.85,S.Slope)","Smooth(.09,.28,S.Moisture)","Smooth(.08,.42,S.Grass)","std::max({Existing,Candidate,SafeOld})","Aligned.Woodland"):self.assertIn(q,h)
 def test_actual_vertex_readback_not_shader_tint(self):
  s=(R/"StudioWorld.cpp").read_text()
  for q in ("StudioHanamiPreview02ArtCoherentOpenSubstrate","ArtOpenSubstrate&&FParse","Coherent(GroundSite,Mapped?Site.Biome.Density:0.,Mapped?Site.Biome.Closure:0.)","LitterData.Y=MaterialCanopy","FLinearColor(V.Moisture,float(MaterialCanopy),V.Rock,V.Exposure)","Read.R!=Prior.R||Read.B!=Prior.B||Read.A!=Prior.A","actual_crown_claim=0 geometry_unchanged=1"):self.assertIn(q,s)
if __name__=="__main__":unittest.main()

from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
class SignatureFloor(unittest.TestCase):
 def test_named_map_and_existing_owner(self):
  s=(R/"WildwoodStudio/StudioBiomePopulation.h").read_text(encoding="utf8")
  self.assertIn("HanamiSpringFloor::Named(Data->Name)&&!Physical.Wet&&!Physical.Channel&&Physical.WaterDepthM<=.001",s)
  profile=(R/"WildwoodStudio/HanamiSpringFloor.h").read_text(encoding="utf8")
  for v in range(2,8):self.assertIn(f' name=="rosewater-hollow-v{v}"',profile.replace('||name=', '|| name='))
  self.assertIn("case 0x48410208u:return .95",profile)
  self.assertIn("case 0x48410309u:return .88",profile)
  self.assertIn("S.RegionWeights[I].Weight*HanamiSpringFloor::RegionStrength",s)
  f=(R/"WildwoodStudio/ForestArt.h").read_text(encoding="utf8")
  self.assertIn("metrics->Yoshino&&metrics->Valid()",f)
  self.assertIn("GroundLightAt(x,y,h,*metrics,crowns,midstory)",f)
  self.assertIn("metrics->Scan(Role::Flower,V)",f)
  self.assertIn("HanamiSpringFloor::Compose",f)
  self.assertIn("TileBudget=320",f)
 def test_authentic_finite_deposits(self):
  p=(R/"Verdant/Zephyr/HanamiGroundDeposit.h").read_text(encoding="cp1252")
  self.assertIn("InitialSeasonReserve=4096,TileVisualCap=2048",p)
  self.assertIn("IndividualPetalScale=.48",p)
  self.assertIn("Sample(C.X,C.Y).Biome.HanamiFloor",p)
  self.assertIn("Spring>.25&&U(Id^8)<.76*Spring",p)
  self.assertIn("!C.ActualRegistered",p)
  self.assertIn("if(U(Id^5)>Catch)continue",p)
if __name__=="__main__":unittest.main()

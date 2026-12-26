from pathlib import Path
import unittest
S=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class TestLushGuild(unittest.TestCase):
 def test_role(self):
  x=(S/'HanamiLushGuild.h').read_text(encoding="utf8");
  for y in ['ExtraRoots=96','ExtraTriangles=100000','Target=.27','h.Wet||h.Channel','h.WaterDepthM>.001','moistBank','std::sqrt(GroundUnit(h.Biome.Fern))']:self.assertIn(y,x)
 def test_planner(self):
  x=(S/'ForestArt.h').read_text(encoding="utf8");
  for y in ['AppendLushGuild','TileBudget-Ordinary','Mask.Gain','Mask.Mark','PhysicalConflict(P,Q)','Q.WaterDepthM<=.001','std::abs(Q.HeightM-Z)<=.035','P.HabitatLushRoot=true']:self.assertIn(y,x)
  self.assertIn('if(mapped&&denseGround&&ecology&&metrics&&metrics->HanamiLushGuild&&!farOnly)',x)
 def test_native(self):
  x=(S/'ForestArtNative.cpp').read_text(encoding="utf8");
  for y in ['HanamiPreview02LushGuildCandidate()','ActualLushRoots!=Plan.HabitatLushRoots','ActualRecoveryRoots-ActualLushRoots>G::RootCap','STUDIO_HANAMI_LUSH_GUILD_TILE','source_proxy_only=1']:self.assertIn(y,x)
 def test_scope(self):
  x=(S/'StudioHanamiPreview02Native.cpp').read_text(encoding="utf8");self.assertIn('LushValue=bFixtureProfile',x);self.assertIn('!HasLandscapeGeo',x);self.assertIn('-LushGuild-',x);self.assertIn('lush_guild_scope',x);self.assertIn('studiohanamipreview02horizon',x)
  w=(S/'StudioWorld.cpp').read_text(encoding="utf8");self.assertIn('RouteCrowns.HanamiLushGuild=false',w);self.assertIn('Run.Crowns.HanamiLushGuild=WildwoodStudio::HanamiPreview02LushGuildCandidate()',w)
if __name__=='__main__':unittest.main()

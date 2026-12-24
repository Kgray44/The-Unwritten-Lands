from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
class StudioSlopePocketsSource(unittest.TestCase):
    def test_habitat_bounds_and_spare_capacity(self):
        art=(ROOT/'Source/UnwrittenLands/WildwoodStudio/ForestArt.h').read_text()
        self.assertIn('Safe(h,.76,1.8)||h.Slope<=.57',art)
        self.assertIn('h.RockPotential>.78||h.Moisture<.14',art)
        self.assertIn('Safe(q,.84,1.65)||q.Wet',art)
        self.assertIn('std::abs(q.HeightM-plane)>.12',art)
        self.assertIn('return Benches>=3;',art)
        self.assertIn('out.SlopePocket=true;',art)
        self.assertIn('p.SlopePocket?8u:',art)
        self.assertIn('if(p.SlopePocket){optionalSlope.push_back(p);continue;}',art)
        self.assertLess(art.index('plan.Items.insert(plan.Items.end(),acceptedScree'),art.index('const auto slopeCapacity='))
        self.assertIn('std::min<std::size_t>(24,TileBudget-plan.Items.size())',art)
        self.assertIn('if(!layered||!metrics->SlopePockets||h.Slope<=.57)continue;',art)
        self.assertIn('const bool standard=Safe(h,.57,1.4)',art)
    def test_private_opt_in_and_actual_native_build(self):
        native=(ROOT/'Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp').read_text()
        world=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
        self.assertIn('Measured.SlopePockets=Measured.CC0Production&&FParse::Param(FCommandLine::Get(),TEXT("StudioSlopePockets"))',native)
        self.assertIn('FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))',native)
        self.assertLess(world.index('!WildwoodStudio::ForestArt::BuildTile'),world.index('STUDIO_SLOPE_POCKETS'))
        self.assertIn('Pockets!=Plan.SlopePocketAccepted||Grasses+Ferns!=Pockets||Pockets>24',world)
        self.assertIn('max_tile_seat_cm=%.6f actual_tile_build=1',world)
if __name__=='__main__':unittest.main()

from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]
class SharedBiome(unittest.TestCase):
    def test_one_family_allocator(self):
        d=R/'Source/UnwrittenLands/Verdant/Ecoregions'
        legacy=(d/'Community.h').read_text();shared=(d/'CommunityComposition.h').read_text();new=(d/'BiomeMapping.h').read_text()
        self.assertNotIn('Allocate(Family::Alpine',legacy+new)
        self.assertIn('return Compose({',legacy);self.assertIn('return Detail::Compose({',new)
        self.assertEqual(shared.count('Allocate(Family::Alpine'),1)
    def test_physical_contact_and_no_runtime_wiring(self):
        d=R/'Source/UnwrittenLands/WildwoodStudio';s=(d/'StudioBiomeField.h').read_text();world=(d/'ForestArt.h').read_text()
        self.assertIn('Physical.Wet||Physical.Channel||Physical.Pond',s)
        self.assertIn('Eco::SoilSource::Proxy',s);self.assertIn('Field.Sample(X,Y)',s)
        self.assertIn('I[Background].Weight=1.-Largest',s);self.assertNotIn('StudioBiomeField.h',world)
if __name__=='__main__':unittest.main()

import unittest
from pathlib import Path
from GrassSwardEvidence import inspect
from ArtEvidence import source
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
def fixture():return '\n'.join([f'STUDIO_GRASS_SWARD_BATCH tile=1,-2 role=5 variant=0 source={source(5,0)} count=4 interaction=1 start_cull_cm=1100 end_cull_cm=2300 actual_registered=1','STUDIO_GRASS_SWARD_TILE tile=1,-2 tier=2 target=10 requested=8 actual=4 parents=2 suitable_m2=20.000000 ellipse_sum_m2=0.560000 ordinary=320 total=324 cap=256 actual_tile_build=1 optical_cover=0','STUDIO_ART tile=1,-2 canopy=0 placements=324'])
class Test(unittest.TestCase):
 def test_exact_native_evidence(self):
    f=fixture();self.assertEqual(inspect(f,2)['actual_unique_children'],4)
    self.assertEqual(inspect(f+'\n'+f,2)['repeats'],1)
    for x,y in [('cap=256','cap=257'),('ordinary=320','ordinary=321'),('canopy=0','canopy=1'),('actual=4','actual=5'),('start_cull_cm=1100','start_cull_cm=1200')]:
        with self.assertRaises(ValueError):inspect(f.replace(x,y),2)
    with self.assertRaises(ValueError):inspect(f)
 def test_native_scope(self):
    f=(ROOT/'ForestArt.h').read_text();n=(ROOT/'ForestArtNative.cpp').read_text();route=(ROOT/'StudioRoute.h').read_text();w=(ROOT/'StudioWorld.cpp').read_text()
    self.assertIn('GrassSwardTier=0',f);self.assertIn('AppendGrassSward(plan,seed,sample,Accept,*metrics,crowns,midstory)',f)
    self.assertIn('Group.Sward?1100:End*4/5',n);self.assertIn('Group.Sward?2300:',n);self.assertIn('Plan.Items.size()-SwardCount>TileBudget',n)
    self.assertIn('StudioGrassSwardPilot',route);self.assertIn('StudioGrassSwardLush',route);self.assertIn('STUDIO_GRASS_SWARD_TILE',w)
if __name__=='__main__':unittest.main()

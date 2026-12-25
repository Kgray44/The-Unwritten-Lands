import unittest
from CanopyGroundEvidence import inspect
class Test(unittest.TestCase):
 def test_real_separate_role_readback(self):
    prefix="STUDIO_CANOPY_GROUND_RESPONSE tile=-1,2 "
    rows=[prefix+"light_band=0 sampled_mass=50 unplanted_by_rule=15 grass=2 fern=20 flower=0 shrub=1 nettle=4 moss=5 light_min=0.100000 light_max=0.260000 actual_tile_build=1 optical_cover=0",
          prefix+"light_band=1 sampled_mass=40 unplanted_by_rule=15 grass=8 fern=8 flower=2 shrub=6 nettle=2 moss=1 light_min=0.300000 light_max=0.620000 actual_tile_build=1 optical_cover=0",
          prefix+"light_band=2 sampled_mass=60 unplanted_by_rule=20 grass=32 fern=2 flower=4 shrub=1 nettle=0 moss=0 light_min=0.680000 light_max=0.950000 actual_tile_build=1 optical_cover=0",
          "STUDIO_ART tile=-1,2 canopy=0 placements=120 assemblies=3"]
    raw="\n".join(rows)
    p=inspect(raw+"\n"+raw)
    self.assertEqual(p["unique_near_tiles"],1);self.assertEqual(p["repeat"],1)
    self.assertGreater(p["bands"]["open"]["grass_per_sampled_mass"],p["bands"]["dense"]["grass_per_sampled_mass"])
    self.assertEqual(p["bands"]["transition"]["shrub"],6);self.assertFalse(p["optical_cover_claim"])
    for bad in (raw.replace("unplanted_by_rule=15","unplanted_by_rule=49"),raw.replace("light_min=0.100000","light_min=0.800000"),raw.replace("optical_cover=0","optical_cover=1"),raw.replace(rows[1],""),raw.replace("placements=120","placements=10")):
        with self.assertRaises(ValueError):inspect(bad)
    with self.assertRaises(ValueError):inspect(raw,False)
if __name__=="__main__":unittest.main()

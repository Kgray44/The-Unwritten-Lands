import unittest
from LitterDriftEvidence import inspect
class Test(unittest.TestCase):
 def test_native_geometry(self):
    i="STUDIO_LITTER_DRIFT_INSTANCE tile=-1,2 id=0000000000000001 parent=0000000000000002 cluster=0000000000000003 niche=2 code=404 source=/Game/UnwrittenLands/Verdant/Arbor/SM_Litter_BirchTorn.SM_Litter_BirchTorn x_m=-4.1 y_m=34.1 scale=1.010000 actual_pose=1 native_terrain_support=1 nonblocking=1 loose_owner=1"
    t="STUDIO_LITTER_DRIFT_TILE tile=-1,2 requested=3 planned=2 rejected=1 actual=1 original_planned=40 actual_total=40 cap=96"
    o="STUDIO_LIFE_TILE tile=-1,2 count=40 planned=42";raw="\n".join((i,t,o))
    out=inspect(raw+"\n"+raw);self.assertEqual(out["actual_unique_instances"],1);self.assertEqual(out["repeated"],1)
    self.assertEqual(out["actual_contact"],"NOT_RUN")
    for bad in (raw.replace("native_terrain_support=1","native_terrain_support=0"),raw.replace("actual=1","actual=2"),raw.replace("parent=0000000000000002","parent=0000000000000000"),raw.replace("planned=42","planned=41"),raw.replace("code=404","code=408"),raw.replace(i,"")):
        with self.assertRaises(ValueError):inspect(bad)
    with self.assertRaises(ValueError):inspect(raw,False)
    self.assertEqual(inspect(o,False),{"enabled":False})
if __name__=="__main__":unittest.main()

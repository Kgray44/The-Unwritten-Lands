import unittest
from MossColonyEvidence import inspect
from ArtEvidence import source
class Test(unittest.TestCase):
 def test_exact_actual_roles(self):
    path=source(17,2)
    first=f"STUDIO_MOSS_COLONY_INSTANCE tile=-1,2 id=0000000000000001 colony=0000000000000002 parent=0000000000000000 niche=1 variant=2 source={path} scale=1.000000 heel_delta_cm=0.001000 corner_delta_cm=0.040000 native_collision=0 rooted=1 actual_instance=1"
    second=f"STUDIO_MOSS_COLONY_INSTANCE tile=-1,2 id=0000000000000003 colony=0000000000000002 parent=0000000000000004 niche=2 variant=2 source={path} scale=1.020000 heel_delta_cm=0.002000 corner_delta_cm=0.050000 native_collision=0 rooted=1 actual_instance=1"
    batch=f"STUDIO_ART_BATCH tile=-1,2 role=17 variant=2 source={path} count=5 interaction=1"
    tile="STUDIO_MOSS_COLONY_TILE tile=-1,2 requested=3 accepted=2 rejected=1 bank=1 root=1 deadfall=0 rock=0 ids=1234567890123456 max_seat_cm=0.150000 actual_tile_build=1"
    route="STUDIO_ART tile=-1,2 canopy=0 placements=100 assemblies=1"
    raw="\n".join((first,second,batch,tile,route));out=inspect(raw+"\n"+raw)
    self.assertEqual(out["actual_unique_instances"],2);self.assertEqual(out["repeat_visits"],1);self.assertFalse(out["release_eligible"])
    for bad in (raw.replace("native_collision=0","native_collision=1"),raw.replace("corner_delta_cm=0.040000","corner_delta_cm=1.040000"),raw.replace("accepted=2","accepted=3"),raw.replace("count=5","count=1"),raw.replace("niche=1","niche=2"),raw.replace(first,""),raw.replace(tile,"")):
      with self.assertRaises(ValueError):inspect(bad)
    with self.assertRaises(ValueError):inspect(raw,False)
    self.assertEqual(inspect(route,False),{"enabled":False})
if __name__=="__main__":unittest.main()

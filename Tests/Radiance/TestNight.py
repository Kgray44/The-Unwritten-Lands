from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import Night


def record(f,sun,moon):
    return (f"RAD_FIELD f={f} fogs=1 suns=2 clouds=1\n"
            f"RAD_VIEW f={f} key=3 cut=0 exposure=23\n"
            f"RAD_FOG f={f} id=10\n"
            f"RAD_METER f={f} key=3 method=1 low=-2 high=-1 up=3 down=2.2 localShadow=.67 gammaW=1.14\n"
            f"RAD_SUN f={f} id=7 index=0 island=0 intensity={sun} pitch=8 cloudShadow=1\n"
            f"RAD_SUN f={f} id=8 index=1 island=1 intensity={moon} pitch=-11 cloudShadow=1\n"
            f"RAD_CLOUD f={f} id=9 windward=1 hasCover=1 cover=-.37 hasDensity=1 density=.006\n")


class Moon(unittest.TestCase):
    def test_active_key_is_not_registration(self):
        text=record(1,0,.17)+record(25,.2,.07)+record(49,9,0)+"RAD_STOP pending=0"
        r=Night.series(text,1,49)
        self.assertEqual([x["phase"] for x in r],["moon","mixed","sun"])
        self.assertEqual(r[0]["lights"][1]["elevation"],11)
        self.assertEqual(r[0]["layer"]["cover"],-.37)
        self.assertEqual(r[0]["submitted_meter"]["gammaW"],1.14)

    def test_map_key_and_absent_material_scalars(self):
        text=record(1,0,.17).replace("island=1","island=0").replace("hasDensity=1","hasDensity=0")
        r=Night.series(text+"RAD_STOP pending=0",1,1)[0]
        self.assertEqual(r["phase"],"other_secondary")
        self.assertIsNone(r["layer"]["density"])

    def test_incomplete_ambiguous_and_invalid(self):
        text=record(1,0,.17)+record(25,1,0)+"RAD_STOP pending=0"
        for old,new in (("RAD_METER","LOST"),("RAD_CLOUD","LOST"),("index=1","index=0"),
                        ("intensity=0","intensity=nan"),("cut=0","cut=1"),("f=25 key=3","f=25 key=4"),
                        ("suns=2","suns=1"),("pending=0","pending=1"),("id=7","id=8")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                Night.series(text.replace(old,new),1,25)

"""No engine launch. Synthetic registration and optional read of a closed stock walk."""
from pathlib import Path
import unittest
from unittest.mock import patch
import CanopyGroves as g


def arm(active):
    site=dict(active=str(int(active)),prefix=g.PREFIX,poses="09aabbccddee1100",original="896",
              draws="1" if active else "0",offers="3" if active else "0",
              families="1" if active else "0",stems="2" if active else "0")
    shoots=[dict(form="113",ordinal=str(j+111),xyz=f"10,{j*3},9",top="2",radius=".6")
            for j in range(2)] if active else []
    fringe=dict(patches="398" if active else "397",fir="113" if active else "111",
                birch="255",pine="232",beech="298",ids="1122334455667788" if active else g.PREFIX,
                candidates="1007" if active else "1004")
    return dict(GROVE_STAND=[site],GROVE_ROOT=shoots,WOODLAND_FRINGE=[fringe])


class TestGroves(unittest.TestCase):
    def test_control_and_slope(self):
        for enabled in (False,True):
            stand,_,points=g.registered(arm(enabled).get,enabled)
            self.assertEqual(len(points),int(stand["stems"]))
            with self.assertRaises(ValueError):
                g.registered(arm(enabled).get,not enabled)

    def test_refusal(self):
        for tag,field,bad in [
            ("GROVE_STAND","prefix","dead"), ("GROVE_STAND","original","895"),
            ("GROVE_STAND","stems","1"), ("GROVE_STAND","families","2"),
            ("GROVE_STAND","poses","0000000000000000"),
            ("GROVE_ROOT","ordinal","112"), ("GROVE_ROOT","form","201"),
            ("GROVE_ROOT","radius","inf"), ("GROVE_ROOT","top","-1"),
            ("GROVE_ROOT","xyz","10,nan,9"),("WOODLAND_FRINGE","birch","254"),
            ("WOODLAND_FRINGE","ids",g.PREFIX), ("WOODLAND_FRINGE","patches","397")]:
            with self.subTest(tag=tag,field=field),self.assertRaises(ValueError):
                data=arm(True)
                data[tag][0][field]=bad
                g.registered(data.get,True)

    def test_direction(self):
        _,_,points=g.registered(arm(True).get,True)
        eye=dict(xyz_cm="0,0,1050",stop="1",direction="0,0",fov="90")
        self.assertGreater(g.reach(eye,points)["possibleOf90"],0)
        for change in (dict(direction="0,180"),dict(xyz_cm="0,0,1200"),dict(xyz_cm="-1100,0,1050")):
            self.assertEqual(g.reach(dict(eye,**change),points)["possibleOf90"],0)
        self.assertEqual(g.reach(eye,points*2),g.reach(eye,points) | {"within20m":4})

    def test_comparison(self):
        def run(i,active):
            stand,final,roots=g.registered(arm(active).get,active)
            return dict(stand=stand,final=final,roots=roots,groups=[],arm=1,back=i%2,
                        eyes=[],deep=[],plots=[],ready={},stops={})
        with patch.object(g,"read",side_effect=run):
            self.assertEqual(g.compare(range(4))["slope"]["stems"],"2")
        for field in ("eyes","deep","groups","roots","plots","ready","back","stops","final"):
            walks=[run(i,i>=2) for i in range(4)]
            walks[-1][field]="invalid"
            with patch.object(g,"read",side_effect=walks),self.assertRaises(ValueError):
                g.compare(range(4))


if __name__=="__main__":
    unittest.main()

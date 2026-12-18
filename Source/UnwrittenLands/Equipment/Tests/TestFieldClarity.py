"""Offline rejection cases for the seven-photo regression. No editor or PNG writes."""
from pathlib import Path
from unittest.mock import patch
import contextlib
import io
import unittest
import CheckFieldClarity as clarity


class TestClarity(unittest.TestCase):
    def test_fine_ring(self):
        log="FIELD_FINE near=184.10000 step=183.89632\nFIELD_WALK PASS\nFIELD_RESTORED fine\n"
        for cm in (184.1,131.5,183.9):
            log+=f"FIELD_LENS mm=200.0 horizontal=10.29 focusCm={cm} f=1.80 bias=0.00 kelvin=0\n"
            log+="GENESIS_PHOTO position=shore fov=10.29\nFIELD_PRINT ok=1\n"
        self.assertEqual(len(list(clarity.fine_readings(log))),3)
        for old,new in (("131.5","184.1"),("183.89632","179.61"),("183.9 ","184.1 "),
                        ("shore","forest"),("1.80","4.00"),("ok=1","ok=0")):
            self.assertIn(old,log)
            with self.assertRaises(AssertionError):
                list(clarity.fine_readings(log.replace(old,new,1)))

    def test_ring_guidance(self):
        log=""
        for name,cue,distance in (("coarse",2,130.),("band",0,181.8),("near",4,181.4),
                                  ("far",3,182.6),("return",0,181.8)):
            log+=f"FIELD_RING cue={cue} lens={distance} centre=182.0\n"*2
            log+=f'FIELD_GUIDE {name}\nTracing Screenshot "ScreenShot00003"\n'
        clarity.ring_readings(log,182.,181.8)
        for old,new in (("cue=4","cue=3"),("cue=0","cue=1"),("centre=182","centre=183"),
                        ("lens=182.6","lens=181.4"),("lens=130.","lens=131.")):
            with self.assertRaises(AssertionError):
                clarity.ring_readings(log.replace(old,new,1),182.,181.8)

    def test_signals(self):
        source = "FIELD_CLARITY PASS\nFIELD_RESTORED finder\n"
        for stage in ("front","side","eye"):
            for side in "lr":
                source+=f"FIELD_GLASS {stage} hand={side} gapCm=2.45\n"
        for mm,cm in zip((24,29,99,99,99,99,24),(2500,560,400,12000,300,12100,2500)):
            source+=f"FIELD_LENS mm={mm} horizontal=35.0 focusCm={cm}\nFIELD_HIST pixels=100 saturated=0 peak=20\n"
        def run(log,detail=.04):
            rows = [(Path(str(i)),None,None) for i in range(7)]
            with patch.object(clarity,"evidence",return_value=rows), \
                 patch.object(clarity,"check",return_value=rows), \
                 patch.object(clarity,"stats",return_value=(100,0,20)), \
                 patch.object(clarity,"measure",side_effect=[(None,None,n) for n in (.03,.03,.01,detail,.03,.04,.05)]), \
                 contextlib.redirect_stdout(io.StringIO()):
                clarity.inspect(log,Path.cwd())
        run(source)
        with self.assertRaises(AssertionError):
            run(source,.011)
        for old,new in (("2.45","0.0"),("hand=l","hand=r"),("=400\n","=220\n"),
                        ("=12000\n","=402\n"),("=300\n","=12000\n"),("=12100\n","=300\n"),
                        ("mm=99 ","mm=100 "),("peak=20","peak=22"),("CLARITY PASS","CLARITY FAIL")):
            self.assertIn(old,source)
            with self.assertRaises(AssertionError):
                run(source.replace(old,new,1))


if __name__=="__main__":
    unittest.main()

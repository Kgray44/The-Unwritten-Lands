"""Log rejection fixtures. No photographs or renderer are simulated."""
import unittest
from unittest.mock import patch
import numpy as np
from CheckFieldFormats import readings,compare


class Formats(unittest.TestCase):
    def test_margins_and_review(self):
        pixels=np.linspace(.1,.7,720).reshape(240,3)
        for bad in (None,1,3,5):
            data=[pixels]*6
            if bad is not None:
                data[bad]=pixels[::-1] if bad==5 else pixels*.28
            with patch("CheckFieldFormats.tiles",side_effect=data):
                if bad is None:
                    compare("full","quick","square","review",1014,550)
                else:
                    with self.assertRaises(AssertionError):
                        compare("full","quick","square","review",1014,550)

    def test_receipts(self):
        def trace(i,w=1014,h=550):
            return f'Tracing Screenshot "ScreenShot{i:05d}" taken with size: {w} x {h}\n'
        text="FIELD_FRAMES source=1014x550\n"
        for n,(left,top,w,h,angle) in enumerate(((94,0,825,550,32.65),(141,0,732,549,29.14),
                (232,0,550,550,22.10),(19,0,976,549,38.22),(0,0,1014,550,39.60)),1):
            modifier,button=("Gamepad_LeftShoulder","Gamepad_FaceButton_Top") if n==3 else ("LeftControl","Tab")
            text+=f"FIELD_INPUT +{modifier} ctrl=1\nFIELD_INPUT +{button} ctrl=1\nFIELD_FRAMES take={n}\n"
            text+=trace(2*n-1)+"FIELD_INPUT +LeftMouseButton ctrl=0\n"
            if n!=5:
                text+=f"FIELD_FORMAT shape={n} source=1014x550 left={left} top={top} size={w}x{h}\n"
            text+=f"FIELD_LENS mm=50.0 horizontal={angle}\nFIELD_GATE reference={'a'*64}\n"
            text+="GENESIS_PHOTO position=shore\n"+trace(2*n,w,h)
            text+=f"FIELD_GATE decoded={'a'*64}\nFIELD_HIST pixels={w*h} saturated=5 peak=10\n"
            text+=f"FIELD_PRINT ok=1 size={w}x{h} throughVerificationMs=130\n"
            if n==3:
                text+="FIELD_REVIEW verified=550x550\n"+trace(11)
                text+="FIELD_FRAMES quick\nFIELD_INPUT +O ctrl=0\nGENESIS_PHOTO position=shore\n"+trace(12)
        text+="FIELD_RESTORED formats\nFIELD_WALK distance=192\nFIELD_FRAMES complete\nFIELD_WALK PASS\n"
        self.assertEqual(len(list(readings(text))),12)
        for old,new in (("left=94","left=95"),("shape=4","shape=3"),("decoded=a","decoded=b"),
                        ("horizontal=32.","horizontal=39."),("verified=","cancelled="),
                        ("ScreenShot00012"+'" taken with size: 1014','ScreenShot00012" taken with size: 550'),
                        ("FIELD_INPUT +Tab","FIELD_INPUT +F"),("FIELD_WALK PASS","FIELD_WALK FAIL")):
            with self.subTest(old=old),self.assertRaises((AssertionError,ValueError)):
                list(readings(text.replace(old,new,1)))

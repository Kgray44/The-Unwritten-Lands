"""Reject changed packaged routes, feature switches and time controls."""
import unittest
from PackagedReport import EVENTS, normalized, read_log


class PackagedReportTests(unittest.TestCase):
    def test_route(self):
        text='''t.MaxFPS = "60"
GENESIS_ISLAND digest=84a44bd3
GENESIS_DISCOVERY gaze=active field=ready
Capture started. CSV ID: 1234
GENESIS_VIEW first=1
GENESIS_VIEW first=0
'''
        text+="".join(f'CSVEvent "Cmd: Input.{key}" [Frame {frame}]\n'*2 for frame,key in EVENTS)
        text+='CSVEvent "Cmd: CsvProfile STOP" [Frame 204]\n'*2
        text+="LogCsvProfiler: Display: Frames : 205\n.CameraCachePrivate = POV=(Location=(X=742.4,\nLog file closed,"
        self.assertEqual(read_log(text,True),("1234",205,742.4,"84a44bd3"))
        with self.assertRaises(ValueError):
            read_log(text,False)
        for old,new in (("Frame 204","Frame 202"),("LeftShift","SpaceBar"),("first=0","first=1"),
                        ("742.4","140"),("Log file closed,",""),("60","120"),("ready","disabled")):
            with self.subTest(old=old),self.assertRaises(ValueError):
                read_log(text.replace(old,new),True)

    def test_flags(self):
        flags=("-unattended -renderoffscreen -windowed -resx=1280 -resy=720 -csvgpustats "
               "-csvcategories=gpumem -savetouserdir")
        self.assertEqual(normalized(flags+" -stockcamera -userdir=test",False),normalized(flags,True))
        for extra in ("-stockcamera","-fieldcamera","-benchmark","-deterministic","-fps=30"):
            with self.subTest(extra=extra),self.assertRaises(ValueError):
                normalized(flags+" "+extra,True)
        with self.assertRaises(ValueError):
            normalized(flags,False)

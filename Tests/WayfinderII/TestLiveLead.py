"""In-memory reader controls. Optional argument is an ordinary closed --roll lit log."""
from pathlib import Path
import sys
import unittest

from LitLoop import check_live, route, verify


class LiveLead(unittest.TestCase):
    def setUp(self):
        self.power = dict(id=17, rev=5, lead=.021)
        self.text = "CUTTER_DRAW f=42 id=713\n" + "SNIP_LIVE \n"*4 + "CUTTER_STOW f=91 id=713 strokes=0"
        self.rows = [dict(tool=16, wire=13, ticket=(1<<62)+i, painted=50+i*10,
                          revision=8, metres=1.05, ohms=.021, run=17, rev=5, watts=9.,
                          amps=-.8, expected=-.8, series=-.8, volts=-.0168, loss=.01344, out=-.83, back=.83)
                     for i in range(4)]

    def test_meter(self):
        check_live(self.text, self.rows, self.power)
        for key, bad in (("painted",41), ("ticket",1<<62), ("tool",9), ("wire",14),
                         ("run",18), ("revision",9), ("rev",6), ("metres",1.07), ("ohms",.022),
                         ("amps",.8), ("expected",0), ("series",.8), ("volts",.0168), ("loss",0), ("out",.83),
                         ("back",0), ("watts",0)):
            with self.subTest(key=key), self.assertRaises(ValueError):
                check_live(self.text, self.rows[:2]+[dict(self.rows[2], **{key:bad})]+self.rows[3:], self.power)
        for text in (self.text+"CUTTER_USE", self.text.replace("strokes=0","strokes=1"),
                     self.text.replace("f=91","f=79"), self.text+"SNIP_LIVE "):
            with self.assertRaises(ValueError):
                check_live(text, self.rows, self.power)

    def test_ground_route(self):
        events = route("ground").split(",")
        frames = [int(item.split(":")[0]) for item in events]
        self.assertEqual(frames, sorted(set(frames)))
        events = [item.split(" Bench")[-1] for item in events]
        self.assertEqual(events.count("LoomPreview"), 2)
        self.assertEqual(events.count("GroundRig"), 2)
        self.assertEqual(events.count("LoomStockDown"), 3)
        self.assertEqual(events.count("LoomRead"), 9)
        first = events.index("LoomPreview")
        second = events.index("LoomPreview", first+1)
        self.assertEqual(events[first+1:first+5], ["Frame","WalkKeyCancelDown","WalkKeyCancelUp","LoomCancelled"])
        self.assertLess(events.index("LoomCancelled"), second)
        self.assertLess(second, events.index("WalkKeyUseDown"))
        self.assertLess(events.index("WalkKeyUseDown"), events.index("LoomStockDown"))
        self.assertEqual(events.count("WalkKeyUseDown"), route().count("BenchWalkKeyUseDown"))

    def test_route(self):
        ordinary = [item.split(":")[1] for item in route().split(",")]
        live = [item.split(":")[1] for item in route("live").split(",")]
        start = live.index("Genesis.BookRoute BenchSnipOff")
        end = live.index("Genesis.BookRoute BenchSnipOff", start+1)
        self.assertEqual(ordinary, live[:start]+live[end+1:])
        self.assertEqual(7, sum(item.endswith(" BenchLoomRead") for item in live[:start]))
        self.assertEqual([item.split("BenchSnip")[1] for item in live[start:end+1] if "BenchSnip" in item],
                         ["Off","ShiftDown","EightDown","EightUp","ShiftUp","On"]+["LiveAim"]*8+
                         ["LiveRead","Tap","LiveRead","DeleteDown","DeleteUp","LiveRead",
                          "YesDown","YesUp","LiveRead","Off"])


if __name__ == "__main__":
    if len(sys.argv) == 2 and not sys.argv[1].startswith("-"):
        print(verify(Path(sys.argv.pop()).read_text(errors="replace")))
    unittest.main()

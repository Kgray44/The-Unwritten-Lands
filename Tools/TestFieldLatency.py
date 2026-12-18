import unittest

from FieldLatency import measure


class Capture(unittest.TestCase):
    sample = ("FIELD_LATENCY ticket=5 mode=2 frames=5 viewing=1 request=1 processed=33 "
              "queued=44 worker=50 read=54 checked=74 delivered=79 done=79.01\n"
              "FIELD_PRINT ok=1 size=640x480 throughVerificationMs=79.1\n")

    def test_queue_and_delivery_are_separate(self):
        row=measure(self.sample)[0]
        self.assertEqual([row[k] for k in ("engine","next_tick","queue","read","verify","to_game")],
                         [32,11,6,4,20,5])
        self.assertEqual(measure(self.sample.replace("viewing=1","viewing=0"))[0]["viewing"],0)

    def test_incomplete_or_ambiguous_capture(self):
        for changed in ("processed=-1","processed=nan","processed=52","processed=inf"):
            with self.assertRaises(ValueError):
                measure(self.sample.replace("processed=33",changed))
        for bad in ("",self.sample.replace(" ok=1"," ok=0"),self.sample.replace("79.1","99.1"),
                    self.sample+"LogPython: Error:",self.sample.splitlines()[0]):
            with self.assertRaises(ValueError):
                measure(bad)

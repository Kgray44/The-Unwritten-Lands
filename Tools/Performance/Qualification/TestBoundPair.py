"""Verification re-probes rejected tickets. Misses consume no bead pair."""
import unittest

from . import BoundPair as pair, RainFrames, WetRain
from .TestWetRain import record


def group(verify, n=1, tag=1):
    hits = n
    water = record(tag, 0, n, n*(3 if verify else 1), hits, 0, 2)
    head = water.split("COST")[0]
    return (water+"\n"+head+f"SLOTS mode=0 frames={n} tickets={4*n} blocked={n} recoverable={n}\n"
            +head+f"BOUND mode=0 frames={n} rejected={2*n} saved={0 if verify else 2*n}")


def sky(verify):
    launch = pair.SKY.replace("PORT", "10023")+(" -VerifyWaterBounds" if verify else "")
    mark = "GENESIS_RAIN_WALK target={} local=0.900 wet=0.500 sun=5.005"
    return "\n".join(["LogInit: Command Line: "+launch, group(verify), mark.format("0.52"),
                      "GENESIS_RAIN_SKY pitch=72.00", mark.format("1.0"), mark.format("1.0"),
                      group(verify, 2, 9), mark.format("0.0"),
                      "GENESIS_RAIN_WALK PASS cm=849.3 retained=0.683", "Log file closed,"])


class Bound(unittest.TestCase):
    def test_probe_conservation_in_both_arms(self):
        output = pair.compare(sky(False), sky(True), "sky")
        self.assertEqual(output["candidate"]["probes"], 2)
        self.assertEqual(output["control_probes"], 6)
        self.assertTrue(output["both_exercised"])
        self.assertIsNone(output["timing"])
        for verify in (False, True):
            rec = WetRain.slot_records(sky(verify), {0}, require_bound=True)
            self.assertEqual(rec[0, 1]["recoverable_pairs"], 1)
            self.assertEqual(rec[0, 1]["saved"], 0 if verify else 2)

    def test_invalid_verified_and_normal_records(self):
        for old, new in (("rejected=2 saved=0", "rejected=2 saved=1"),
                         ("probes=3", "probes=2"), ("creek=1", "creek=2"),
                         ("BOUND mode=0", "BOUND mode=3"), ("BOUND mode=0 frames=1", "BOUND mode=0 frames=2"),
                         ("[  1]LogTemp: Display: GENESIS_RAIN_BOUND", "[  2]LogTemp: Display: GENESIS_RAIN_BOUND"),
                         ("rejected=4", "rejected=5"), ("-VerifyWaterBounds", "-VerifyWaterBounds=0"),
                         ("-VerifyWaterBounds", "-VerifyWaterBounds -VerifyWaterBounds"),
                         ("-VerifyWaterBounds", ""), ("BOUND", "lost")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                WetRain.slot_records(sky(True).replace(old, new, 1), {0})
        for extra in ("\nGENESIS_RAIN_BOUND", "\nVisible rain contact rejected by the water bound"):
            with self.assertRaises(ValueError):
                WetRain.slot_records(sky(False)+extra, {0})
        with self.assertRaises(ValueError):
            WetRain.slot_records(sky(False).replace("saved=2", "saved=0"), {0})

    def test_delta_even_when_cumulative_passes(self):
        # Two admissible hits cumulatively, but the second interval alone
        # spends three attempts on rejects and still reports a hit.
        alternate = sky(True).replace("rejected=2", "rejected=1")
        with self.assertRaises(ValueError):
            WetRain.slot_records(alternate, {0})

    def test_early_exit_and_legacy(self):
        for text in ("GENESIS_RAIN_BOUND", "-VerifyWaterBounds", "-RainSky"):
            with self.assertRaises(ValueError):
                RainFrames.analyze(text, [], [], paired=False)
        old = "\n".join(group(False).splitlines()[:-1]).replace("tickets=4", "tickets=2")
        self.assertNotIn("saved", WetRain.slot_records(old, {0})[0, 1])
        with self.assertRaises(ValueError):
            WetRain.slot_records(old, {0}, require_bound=True)

    def test_control_identity_and_coverage(self):
        for old, new in (("pitch=72", "pitch=62"), ("-RainSky", "-RainSky -PairTrace"),
                         ("0.683", "0.681"), ("peak_quads=13", "peak_quads=15"),
                         ("ground=3", "ground=2"), ("PASS", "FAIL"), ("Log file closed,", ""),
                         ("-VerifyWaterBounds", "")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                pair.compare(sky(False), sky(True).replace(old, new, 1), "sky")
        with self.assertRaises(ValueError):
            pair.compare(sky(True), sky(False), "sky")

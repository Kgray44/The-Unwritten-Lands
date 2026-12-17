"""Small synthetic logs for the two isolated 071 screenshot diagnostics."""
import unittest

from . import Waterline as w


def line(frame, body):
    prefix = "LogPython: " if body.startswith("WADE ") else "LogTemp: Display: "
    return f"[2026.12.17-12.00.00:111][{frame%1000:3}]{prefix}GENESIS_{body}"


def strike(frame, time, adjustment=False, source="socket", delta=None):
    shift = 30 if adjustment else 0
    final = 10 if adjustment else 40
    if delta is None:
        delta = shift
    lines = []
    if adjustment:
        lines.append("WATERLINE depth_cm=65.0 weight=1.000 toe_cm=40.00 final_cm=10.00 shift_cm=30.00")
    lines.append("FOOTFALL emitted=31 speed=430.0 creek=0 depth_cm=64.75 current_cm_s=0.01/-0.03 "
                 "along_cm_s=0.01 carry_cm_s=0.01/-0.02 gain=0.8600")
    if source == "centre":
        lines.append("RING x_cm=12200.0 depth_cm=64.8 foot=-1 offset_cm=0.0")
    else:
        lines.extend([f"RING x_cm=12200.0 depth_cm=64.8 foot=0 offset_cm={final}.0",
                      f"WAKE_CONTACT frame={frame} time={time:.4f} bone=ball_l source={source} "
                      f"delta_cm={delta:.4f} world=(12240.000,0.000) local=(0.000,40.000)"])
    return [line(frame, body) for body in lines]


def fixture(boots=False, first=None, last=None):
    mode = "-WadeBoots" if boots else "-WadeBow"
    log = ['LogInit: Command Line: -ExecCmds="py Wade.py" '+" ".join(w.FLAGS)+" "+mode,
           "GENESIS_ISLAND digest=84252641 vertices=66049",
           "LogWorld: Bringing World /Game/UEDPIE_0_L_Windward.L_Windward up for play test",
           "GENESIS_ISLAND digest=84252641 vertices=66049"]
    if boots:
        log.append(line(955, "VIEW first=1 pawn=BP_ThirdPersonCharacter_C_0"))
    log.extend(strike(995, 21.) if first is None else first)
    if boots:
        log.append(line(998, "WADE boots entering"))
    log.append(line(998, "WADE entered x=12000.00 feet_cm=-8.00"))
    log.extend(strike(1007, 21.2, True) if last is None else last)
    if not boots:
        log.extend(line(1010+i, f"WADE bow target={t}.0 feet_cm=-{t}.20") for i, t in enumerate(w.TARGETS[:-1]))
    log.append(line(1019, "WADE deep x=13200.00 feet_cm=-122.00 old_x=12345.00"))
    if not boots:
        log.append(line(1020, "WADE bow target=130.0 feet_cm=-131.00"))
    log.append(line(1024, "RETURN nearby=1 feet_cm=-145.1"))
    if boots:
        log.extend([line(1024, "VIEW first=0 pawn=BP_ThirdPersonCharacter_C_0"),
                    line(1024, "WADE boots restored")])
    log.extend([line(1024, "WADE return x=11000.00 peak=13700.00 extra_cm=1355.00"),
                line(1088, "WADE PASS dry_x=11001.00 feet_cm=35.40"),
                "LogExit: Exiting.", "Log file closed, test"])
    return "\n".join(log)


class WaterlineChecks(unittest.TestCase):
    def reject(self, log, changes):
        for old, new in changes:
            self.assertIn(old, log)
            with self.subTest(old=old, new=new), self.assertRaises(ValueError):
                w.analyze(log.replace(old, new, 1))

    def test_wrap_and_views(self):
        for boots in (True, False):
            result = w.analyze(fixture(boots))
            self.assertEqual(result["view"], "Boots" if boots else "Bow")
            self.assertEqual((result["adjusted"], result["strikes"], result["emitted"]), (1, 2, 62))
            self.assertEqual(result["min_observed_gap_s"], .2)
            self.assertIsNone(result["timing"])

    def test_same_type_resample(self):
        for original in ("sea", "creek"):
            self.assertTrue(w.eligible(36, 0, True, original, original, .01))
        for candidate in (None, "creek", "other"):
            self.assertFalse(w.eligible(60, 0, True, "sea", candidate, 1.))
        for depth, foot, pose, clear in ((35, 1, True, 2), (41, -1, True, 2),
                                         (46, 1, False, 2), (60, 1, True, 0)):
            self.assertFalse(w.eligible(depth, foot, pose, "sea", "sea", clear))
        self.assertFalse(w.eligible(60, 0, True, None, None, 1.))

    def test_unadjusted_strike_and_no_pose(self):
        # A deep original hit does not prove that a line resample succeeded.
        report = w.analyze(fixture(first=strike(995, 21., source="centre")))
        self.assertEqual(report["unadjusted"], 1)
        self.assertEqual(report["sources"]["centre"], 1)
        self.assertIsNone(report["min_observed_gap_s"])
        with self.assertRaises(ValueError):
            w.analyze(fixture(last=strike(1007, 21.2, True, "centre")))
        with self.assertRaises(ValueError):
            w.analyze(fixture(last=strike(1007, 21.2)))

    def test_supported_origin_is_not_the_evaluated_toe(self):
        report = w.analyze(fixture(True, last=strike(1007, 21.2, True, "support", 23)))
        self.assertEqual(report["sources"]["support"], 1)
        self.assertEqual(report["steps"][-1]["delta_cm"], 23)
        with self.assertRaises(ValueError):
            w.analyze(fixture(True, last=strike(1007, 21.2, True, "socket", 23)))

    def test_blend_and_outward_shift(self):
        partial = fixture(first=strike(995, 21., True, "socket", 6))
        partial = partial.replace("depth_cm=65.0 weight=1.000 toe_cm=40.00 final_cm=10.00 shift_cm=30.00",
                                  "depth_cm=47.5 weight=0.500 toe_cm=40.00 final_cm=46.00 shift_cm=6.00", 1)
        partial = partial.replace("offset_cm=10.0", "offset_cm=46.0", 1)
        self.assertEqual(w.analyze(partial)["farther_from_centre"], 1)
        self.reject(partial, [("weight=0.500", "weight=0.504"), ("toe_cm=40.00", "toe_cm=18.00"),
                              ("offset_cm=46.0", "offset_cm=46.1")])
        with self.assertRaises(ValueError):
            w.analyze(partial.replace("47.5 weight=0.500", "36.0 weight=0.005"))

    def test_missing_mixed_and_reordered(self):
        s = strike(1007, 21.2, True)
        for bad in (s[1:], s[:1]+s[2:], s[:2]+s[3:], s[:3], s+s, [s[1], s[0], *s[2:]]):
            with self.assertRaises(ValueError):
                w.analyze(fixture(last=bad))
        self.reject(fixture(), [("creek=0", "creek=1"), ("creek=0 ", ""), ("foot=0", "foot=1"),
                                ("source=socket", "source=stale"), ("depth_cm=64.8", "depth_cm=65.1"),
                                ("delta_cm=0.0000", "delta_cm=0.0100"), ("emitted=31", "emitted=53"),
                                ("emitted=31", "emitted=nan"), ("delta_cm=30.0000", "delta_cm=30.0060")])

    def test_clock_and_prefix(self):
        self.reject(fixture(), [("frame=1007", "frame=1008"), ("[  7]LogTemp", "[  8]LogTemp"),
                                ("time=21.2000", "time=21.1699"), ("frame=1007", "frame=7")])
        self.assertEqual(w.analyze(fixture(last=strike(1007, 21.17, True)))["min_observed_gap_s"], .17)

    def test_gap_around_centre_is_not_an_adjacent_clock(self):
        start = strike(995, 21.)+strike(1001, 21.2, source="centre")
        with self.assertRaises(ValueError):
            w.analyze(fixture(first=start))
        result = w.analyze(fixture(first=start, last=strike(1007, 21.4, True)))
        self.assertIsNone(result["min_observed_gap_s"])

    def test_route_closure(self):
        self.reject(fixture(), [("-WadeBow", "-WadeBoots -WadeBow"), ("-WadeBow", "-WadeBow -OpticsTrial"),
                                ("Wade.py", "CreekReview.py"), ("UEDPIE_0", "UEDPIE_1"),
                                ("84252641", "84252642"), ("LogExit:", "LogPython: Error:"),
                                ("Log file closed,", ""), ("closed, test", "closed, test\ntrailing"),
                                ("WADE PASS", "WADE DEFER"), ("-CoastShots", "-WakeProfile"),
                                ("LogInit:", "Capture started. CSV ID: X\nLogInit:")])

    def test_recovery_and_targets(self):
        self.reject(fixture(), [("130.0 feet_cm=-131.00", "130.0 feet_cm=-110.00"),
                                ("target=85.0", "target=86.0"), ("extra_cm=1355.00", "extra_cm=1355.10"),
                                ("feet_cm=-145.1", "feet_cm=-120.0"), ("feet_cm=35.40", "feet_cm=2.00")])
        self.reject(fixture(True), [("boots restored", "boots entering"),
                                    ("first=0", "first=1"), ("VIEW first=0", "VIEW first=0 pawn=other")])


if __name__ == "__main__":
    unittest.main()

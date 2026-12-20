"""Synthetic records using the real RQ03 command order. Does not run a game."""
from pathlib import Path
import re
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools" / "Radiance"))
from LeadContinuity import board, measure, compare
from RadianceWalk import sequence


def fixture(retain=False, receipt=True, undo=991):
    lines = ["BENCH_WIRING lamps=3 branches=3 wires=7"]
    for running in [1, 0, 1]:
        lines.append(f"BENCH_METER turning={running} rpm={running} lamps=2 watts={running} "
                     f"editable={1-running} lit={2*running}")
    commands = re.findall(r"Genesis.BookRoute (Bench\w+)", sequence("RQ03"))
    cut = commands.index("BenchSide")
    events = [f"BENCH_REVIEW command={cmd} accepted=1" for cmd in commands]
    lines += events[:cut]
    posts = {15: ("8.0", "11.0"), 16: ("11.1", "12.0"), 17: ("12.1", "8.1"),
             18: ("13.0", "11.1"), 19: ("8.1", "13.1"), 20: ("14.0", "11.1"),
             21: ("8.1", "14.1")}
    blue = list(posts)[2::2]
    edits = {740: [15], 775: [15, 16], 817: [15, 16, 17], 852: [15, 16, 17, 18],
             887: [15, 16, 17, 18, 19], 922: [15, 16, 17, 18, 19, 20],
             964: list(posts), 979: blue, undo: list(posts)}
    old = []
    for f in [*list(edits)[:6], *range(964, undo+10)]:
        if f in edits:
            for dst, i in enumerate(edits[f]):
                src = old.index(i) if i in old else -1
                kept = int(src >= 0 and (retain or src == dst))
                if receipt:
                    lines.append(f"MOTION_REBIND f={f} id={i} fromSlot={src} toSlot={dst} retained={kept}")
                a, b = posts[i]
                awake = int(not retain or i not in blue or f <= 964)
                reset = int(not (retain and kept))
                lines.append(f"MOTION_LEAD f={f} id={i} from={a} to={b} reset={reset} awake={awake}")
            old = edits[f]
        elif f == 966:
            lines.append("MOTION_LEAD f=966 id=19 from=8.1 to=13.1 reset=0 awake=0")
        lines.append(f"MOTION_HOST f={f} view=1 yaw=42.0 trial=0 saved=-1 reduced=0")
        lines.append(f"RAD_BUFFER f={f} size=1280,720 format=18")
        lines.append(f"RAD_VIEW f={f} key=11 cut=0 primary=0,0,1280,720 secondary=1280,720 "
                     "output=0,0,1280,720 target=1280,720 method=1 dynamic=1 aa=4 historyPct=200 "
                     "historySamples=16 blurMax=5 blurShow=1 dofShow=1 dofQuality=2 scale=1 "
                     "crop=1 overscan=1 hdrTarget=0 format=0 gamut=0 "
                     "blur=.5 blurQuality=4 fov=66 focus=0 iris=4 evBias=-.5 dpi=1 mode=2 hdr=0")
        for i in old:
            y = 330 if retain or f not in (979, undo) else 338
            continuous = retain and i in blue
            gen = i if continuous else i + 100*(int(f >= 979) + int(f >= undo))
            pair = int(continuous or f not in (979, undo))
            lines.append(f"RAD_POINT f={f} key=11 tag=Lead_{i} vertex=48 xy={700+i},{y} z=590 gen={gen} pair={pair}")
    lines += events[cut:] + ["LogExit: Exiting"]
    return "\n".join(lines)


class CheckBindings(unittest.TestCase):
    def test_preserved_slots_match_undo_by_id(self):
        a, b = measure(fixture()), measure(fixture(True))
        delta = compare(a, b)
        self.assertTrue(delta["explicit_retention_contrast"])
        self.assertEqual(delta["rebind_records"], [38, 38])
        self.assertEqual(len(delta["changes"]), 6)
        for row in delta["changes"]:
            self.assertEqual(row["jump_px"], [8., 0.])
            self.assertEqual(row["awake"], [1, 0])
            self.assertEqual(row["reset"], [1, 0])
            self.assertEqual(row["depth_matches"], [0, 0])

    def test_missing_rebind_means_unknown(self):
        a = measure(fixture(receipt=False))
        self.assertIsNone(a["events"]["delete"][17]["retained"])
        delta = compare(a, measure(fixture(True)))
        self.assertTrue(delta["candidate_retained_all"])
        self.assertFalse(delta["explicit_retention_contrast"])

    def test_no_credit_for_same_binding(self):
        a = measure(fixture(True))
        self.assertFalse(compare(a, a)["explicit_retention_contrast"])

    def test_every_installation_and_undo_receipt_is_required(self):
        sample = fixture(True)
        moves = [line for line in sample.splitlines() if line.startswith("MOTION_REBIND")]
        self.assertEqual(len(moves), 38)
        for line in moves:
            with self.subTest(missing=line), self.assertRaises(ValueError):
                board(sample.replace(line, ""))
        for frame in (740, 922, 964, 979, 991):
            with self.subTest(missing=frame), self.assertRaises(ValueError):
                board(sample.replace(f"MOTION_REBIND f={frame} ", "LOST "))

    def test_new_and_restored_leads_have_no_source_or_history(self):
        sample = fixture(True)
        for original, fault in [("id=21 fromSlot=-1", "id=21 fromSlot=6"),
                                ("f=991 id=15 fromSlot=-1", "f=991 id=15 fromSlot=0"),
                                ("f=991 id=18 fromSlot=-1 toSlot=3 retained=0",
                                 "f=991 id=18 fromSlot=-1 toSlot=3 retained=1"),
                                ("f=991 id=20 fromSlot=-1 toSlot=5", "f=991 id=20 fromSlot=-1 toSlot=1"),
                                ("f=991 id=15 from=8.0 to=11.0 reset=1", "f=991 id=15 from=8.0 to=11.0 reset=0"),
                                ("f=979 id=17 from=12.1 to=8.1 reset=0", "f=979 id=17 from=12.1 to=8.1 reset=1"),
                                ("f=964 id=16 fromSlot=1", "f=964 id=16 fromSlot=-1"),
                                ("f=775 id=16 from=11.1", "f=775 id=16 from=11.0")]:
            with self.subTest(original=original), self.assertRaises(ValueError):
                board(sample.replace(original, fault, 1))

    def test_wrong_id_post_slot_or_incomplete_log(self):
        sample = fixture()
        for original, fault in [("id=17 from=12.1", "id=22 from=12.1"),
                                ("f=979 id=19 from=8.1", "f=979 id=19 from=8.0"),
                                ("fromSlot=4", "fromSlot=5"),
                                ("fromSlot=4", "fromSlot=4 fromSlot=4"),
                                ("toSlot=6", ""),
                                ("retained=0", ""),
                                ("MOTION_REBIND f=979 id=19", "LOST"),
                                ("f=991 id=21 from=", "f=991 id=19 from="),
                                ("f=979 id=19 from=", "f=980 id=19 from="),
                                ("BenchRemoved accepted=1", "BenchRemoved accepted=0"),
                                ("awake=0", "awake=7"), ("LogExit: Exiting", "")]:
            with self.subTest(original=original), self.assertRaises(ValueError):
                board(sample.replace(original, fault, 1))

    def test_receipts_cannot_hide_a_broken_render_pair_or_stale_wire(self):
        sample = fixture(True)
        for frame, i, fault in [(979, 17, "pair=0"), (992, 21, "gen=77"),
                                (991, 15, "pair=1"), (979, 15, "stale")]:
            prefix = f"RAD_POINT f={frame} key=11 tag=Lead_{i} "
            if fault == "stale":
                broken = sample + "\n" + prefix + "vertex=48 gen=15 pair=1"
            else:
                field = fault.split("=")[0]
                broken = re.sub(f"({prefix}.*?){field}=\\d+", rf"\g<1>{fault}", sample)
            with self.subTest(frame=frame, fault=fault), self.assertRaises(ValueError):
                measure(broken)

    def test_projection_requires_uninterrupted_fixed_camera(self):
        sample = fixture()
        for original, fault in [("RAD_VIEW f=990", "MISSING"),
                                ("f=979 key=11 cut=0", "f=979 key=11 cut=1"),
                                ("f=991 view=1", "f=991 view=0"),
                                ("f=992 view=1 yaw=42.0", "f=992 view=1 yaw=40.0"),
                                ("RAD_POINT f=979 key=11 tag=Lead_17 vertex=48", "MISSING"),
                                ("xy=717,338", "xy=-1,-1"),
                                ("RAD_BUFFER f=979 size=1280", "RAD_BUFFER f=979 size=640"),
                                ("xy=717,338", "xy=nan,338")]:
            with self.subTest(original=original), self.assertRaises(ValueError):
                measure(sample.replace(original, fault, 1))

    def test_compare_refuses_simultaneous_blur_or_route_change(self):
        for source, target in [("blur=.5", "blur=.0"), ("xy=717,330", "xy=715,330"),
                               ("historySamples=16", "historySamples=8"), ("crop=1", "crop=.8")]:
            with self.subTest(source=source), self.assertRaises(ValueError):
                compare(measure(fixture()), measure(fixture(True).replace(source, target)))


if __name__ == "__main__":
    unittest.main()

"""Synthetic two-clock receipts including global counter wrap in printed rows."""
from copy import deepcopy
import re
import unittest

from . import TurnClock as C
from .TestTurnWork import native, joined


def stamped(rows, anchors=(5121,5483,5843,6203,6563)):
    text = joined(rows)
    updates = iter(data["frame"] for _,data in rows)
    anchors = iter(anchors)
    def stamp(row):
        frame = next(updates if "TURN_WORK" in row[0] else anchors)
        return row[0].replace("[  1]", f"[{frame%1000:3}]")
    return re.sub(r"(?m)^\[[\d.:-]+\]\[  1\]Log.*?GENESIS_TURN(?:_WORK| START| LEG) ",stamp,text)


class Clock(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rows = native()
        for i,(_,r) in enumerate(cls.rows):
            r["frame"] += (i >= 1)+2*(i >= 24)
        cls.text = stamped(cls.rows)

    def test_world_clock_and_truncated_frame(self):
        self.assertEqual(C.witness(self.text,self.rows,2.),
                         dict(native_updates=260, route_anchors=5, extra_editor_frames=3))

    def test_bad_boundary_or_prefix(self):
        for correct, bad in (("[121]","[120]"),("[483]","[492]"),("[  6]","[  7]"),("[203]","[202]")):
            self.assertIn(correct,self.text)
            with self.assertRaises(ValueError):
                C.witness(self.text.replace(correct,bad),self.rows,2.)

    def test_backward_excess_or_sequence_restart(self):
        for index,field,change in ((24,"frame",1),(0,"frame",1000),(24,"seq",-24),(25,"game",.1)):
            rows = deepcopy(self.rows)
            rows[index][1][field] += change
            with self.assertRaises(ValueError):
                C.witness(stamped(rows),rows,2.)
        rows = deepcopy(self.rows)
        for _,row in rows[25:]:
            row["frame"] += 4
        with self.assertRaises(ValueError):
            C.witness(stamped(rows),rows,2.)


if __name__ == "__main__":
    unittest.main()

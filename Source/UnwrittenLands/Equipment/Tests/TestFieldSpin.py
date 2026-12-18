"""Offline negative cases for the continuous turn log reader."""
import contextlib
import io
import math
import unittest

from CheckFieldSpin import review


def replay():
    for mode in ("stowed", "held", "raised"):
        for i in range(1, 121):
            yaw = 6*(i if i<=60 else 120-i)
            pitch = -26-(56 if i<=60 else 68)*math.sin(i*math.pi/60)
            grip = "" if mode=="stowed" else " rCm=.1 lCm=.2 button=1.77 rise=5."
            yield f"FIELD_SPIN {mode} i={i} yaw={yaw} pitch={pitch} lag=6.0{grip}"
    yield "FIELD_SPIN COMPLETE"
    yield "FIELD_WALK PASS"


class TestSpin(unittest.TestCase):
    def test_turn(self):
        with contextlib.redirect_stdout(io.StringIO()):
            review("\n".join(replay()))

    def test_faults(self):
        frames = "\n".join(replay())
        for old, new in [("lag=6.0","lag=65"), ("rise=5.","rise=-2"), ("button=1.77","button=5"),
                         ("lCm=.2","lCm=3"), ("i=30 ","i=31 "), ("rCm=.1","rCm=nan"),
                         ("PASS","FAIL"), ("i=61 yaw=354","i=61 yaw=366")]:
            with self.subTest(old=old), contextlib.redirect_stdout(io.StringIO()), self.assertRaises(ValueError):
                review(frames.replace(old, new, 1))

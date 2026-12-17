import unittest

from MeadowPulse import intervals


def trace(order, flags="", restored=True):
    # Capture begins before the engine's frame number wraps.
    lines=[flags, "[940]LogCsvProfiler: Display: Capture Starting"]
    for i,state in enumerate(order):
        lines.append(f"[{(950+i*50)%1000:3d}]LogPython: GENESIS_MEADOW_PULSE "
                     f"age={.5+2*i} visible={state} batches=103 patches=8269")
    lines.append("[150]LogCsvProfiler: Display: Capture Ending")
    if restored:
        lines.append("GENESIS_MEADOW_STEADY PASS wind=17.709 restored")
    return "\n".join(lines)


class TestMeadowPulse(unittest.TestCase):
    def test_wrap_and_order(self):
        direct=intervals(trace("0101",restored=False),210)
        self.assertEqual(direct[0],(False,18,55))
        self.assertEqual(direct[-1],(True,168,205))
        reverse=intervals(trace("1010","-SteadyMeadow -ReverseMeadow"),210)
        self.assertEqual(reverse,[(not state,a,b) for state,a,b in direct])

    def test_reject_invalid_evidence(self):
        good=trace("0101","-SteadyMeadow")
        for data in (trace("1010"),trace("0101","-SteadyMeadow",False),
                     good.replace("8269","8268",1),good.replace("[150]","[151]"),
                     good.replace("[950]","[990]"),trace("010")):
            with self.subTest(trace=data), self.assertRaises(ValueError):
                intervals(data,210)

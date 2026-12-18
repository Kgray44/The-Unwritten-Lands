"""Synthetic builds only. Do not turn a solo waterline log into a pair."""
from itertools import product
import unittest

from . import MeadowReplay as M, Receipt, Windward
from .TestReceipt import memory, windward


def insert_rocks(log, rows):
    out = []
    for line in log.splitlines():
        if "GENESIS_DISCHARGE " in line:
            out.append(line.split("GENESIS_DISCHARGE ")[0]+"GENESIS_"+Windward.ROCK)
            rows.append(out[-1])
        out.append(line)
    return "\n".join(out)


class Waterline(unittest.TestCase):
    def test_coherent_inputs(self):
        a, b = M.WATER_REVISIONS
        for values in product(*zip(a, b, strict=True)):
            if values == a or values == b:
                M.verify_water(values)
            else:
                with self.assertRaises(ValueError):
                    M.verify_water(values)
        with self.assertRaises(ValueError):
            M.verify_water((*a, b[0]))

    def test_current_requires_matching_rock_foam_and_query(self):
        for values in product(*zip(*M.WATER_REVISIONS, M.FLOW_WATER, strict=True)):
            for corrected in (True,False):
                if values in ((M.FLOW_WATER,) if corrected else M.WATER_REVISIONS):
                    M.verify_water(values, corrected=corrected)
                else:
                    with self.assertRaises(ValueError):
                        M.verify_water(values, corrected=corrected)

    def test_observed_rock_required_by_each_declared_build(self):
        legacy, csv = windward()
        rows = []
        current = insert_rocks(legacy, rows)

        def read(log, waterline=True):
            return Receipt.read(memory(log), memory(csv), windward_v7=True, waterline=waterline)

        self.assertEqual(read(current)["windward"]["rock_records"], 3)
        with self.assertRaises(ValueError):
            read(legacy)
        with self.assertRaises(ValueError):
            read(current, False)
        one, two, three = rows
        for variant in (current.replace(one+"\n", ""), current.replace(three, two),
                        current.replace("1.357278255339", "1.357278255338", 1),
                        current.replace(one, one.replace("LogTemp", "LogPython")),
                        current.replace(one, one+"\n"+two),
                        current.replace(two, "").replace(three, ""),
                        current.replace(three+"\n", "").replace("GENESIS_PAIR settled", three+"\nGENESIS_PAIR settled"),
                        current.replace("GENESIS_CHANNEL_ROCK", "GENESIS_CHANNEL_ROCK_DUP"),
                        current.replace("GENESIS_CHANNEL_ROCK", "GENESIS_channel_rock", 1)):
            for enabled in (True, False):
                with self.assertRaises(ValueError):
                    read(variant, enabled)

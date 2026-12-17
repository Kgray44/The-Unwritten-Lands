import unittest

from Alluvium import sorted_bed, CONTROLS
from Riverbed import riverbed
from StrandSand import transform
from WildFloor import FLOOR


class AlluvialLayer(unittest.TestCase):
    def test_sediment_only(self):
        original=riverbed(transform(FLOOR))
        candidate=sorted_bed(original)
        self.assertEqual(candidate.count("for ("),original.count("for ("))
        self.assertEqual(candidate.count("float mask = loose"),1)
        self.assertIn("shingle,gravel",candidate)
        for name in CONTROLS:
            self.assertEqual(candidate.count(name),1)
        for edited in ("",candidate,original+original):
            with self.assertRaises(ValueError):
                sorted_bed(edited)

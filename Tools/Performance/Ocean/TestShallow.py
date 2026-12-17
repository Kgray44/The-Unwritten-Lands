"""In-memory 073/074 threshold and observable-call fixtures. No UE session."""
from math import copysign, inf, nan, nextafter
from pathlib import Path
import unittest
from unittest.mock import Mock

from . import Shallow as S


class ShallowTests(unittest.TestCase):
    def test_073_074_identity_and_drift(self):
        result = S.report()
        self.assertEqual(result["synthetic_callbacks"], 7)
        self.assertEqual(result["decision"], "retain stock socket queries")
        root = Path(__file__).resolve().parents[3] / "Source/UnwrittenLands"
        for name, before, after in (
            ("Shore.cpp", b"SmoothStep(4.,19.,Depth)", b"SmoothStep(5.,19.,Depth)"),
            ("CoastStep.h", b"1.-hip/15.", b"1.-hip/16."),
        ):
            data = (root / name).read_bytes().replace(b"\r\n", b"\n")
            S.check(name, data.replace(b"\n", b"\r\n"))
            self.assertIn(before, data)
            with self.assertRaises(ValueError):
                S.check(name, data.replace(before, after, 1))
            with self.assertRaises(ValueError):
                S.check(name, data + b"// changed")
            with self.assertRaises(ValueError):
                S.check("Unknown.cpp", data)

    def test_shallow_and_boundary_still_query_and_retain_weight(self):
        for depth in (.25, 3.5, nextafter(4., -inf), 4.):
            callback = Mock(return_value=9.)
            sample = S.observe(depth, callback)
            callback.assert_called_once_with()
            self.assertEqual(sample["blend"], 0.)
            self.assertEqual(sample["component"], 2.)
            self.assertEqual(sample["first_weight"], sample["second_weight"])
            self.assertGreater(sample["first_weight"], 0.)
        self.assertEqual(sample["first_weight"], 1.)

    def test_first_positive_blend_and_merge_are_independent(self):
        self.assertGreater(S.observe(nextafter(4., inf), lambda: 8.)["blend"], 0.)
        self.assertEqual(S.observe(11.5, lambda: 8.)["component"], 5.)
        self.assertEqual(S.observe(19., lambda: 8.)["component"], 8.)
        merged = S.observe(4., lambda: 8., immersed=94.)
        self.assertEqual((merged["first_weight"], merged["second_weight"]), (1., 0.))
        self.assertEqual(merged["component"], 1.)

    def test_failed_socket_attempt_can_emit_diagnostics(self):
        effects = []

        def failed_lookup():
            effects.append("synthetic diagnostic")
            return None

        for depth in (-.1, 0.):
            self.assertEqual(S.observe(depth, failed_lookup), dict(state="dry"))
        self.assertEqual(S.observe(4., None)["state"], "no-mesh")
        self.assertFalse(effects)
        for depth in (1., 4., 5.):
            sample = S.observe(depth, failed_lookup)
            self.assertEqual((sample["state"], sample["component"]), ("fallback", 2.))
        self.assertEqual(len(effects), 3)

    def test_success_can_have_effects_even_when_the_result_is_unchanged(self):
        callback = Mock(side_effect=[1., 7.])
        equal = [S.observe(4., callback) for _ in range(2)]
        self.assertEqual(equal[0], equal[1])
        self.assertEqual(callback.call_count, 2)

    def test_signed_zero_is_not_a_bitwise_proof(self):
        sample = S.observe(4., lambda: 0., centre=-0., base=-1.)
        self.assertEqual(sample["component"], -0.)
        self.assertFalse(sample["centre_bits_preserved"])
        self.assertEqual(copysign(1., sample["component"]), 1.)

    def test_unknown_or_overflowing_geometry_never_qualifies(self):
        for bad in (nan, inf, -inf, True):
            with self.assertRaises(ValueError):
                S.observe(bad, lambda: 0.)
            callback = Mock(return_value=bad)
            with self.assertRaises(ValueError):
                S.observe(4., callback)
            callback.assert_called_once_with()
        with self.assertRaises(ValueError):
            S.observe(4., lambda: 1e308, centre=-1e308)


if __name__ == "__main__":
    unittest.main()

"""No captured images required. The optional pixel diagnostics use NumPy."""
import ast
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from . import WaterReceivers as W

try:
    import numpy as np
except ImportError:
    np = None


class Receivers(unittest.TestCase):
    def test_reference_windows_and_exposures(self):
        tree = ast.parse((Path(__file__).resolve().parents[2]/"WaterEdges.py").read_text())
        windows, = [n.value for n in tree.body if isinstance(n, ast.Assign)
                    and getattr(n.targets[0], "id", "") == "WINDOWS"]
        self.assertEqual(ast.literal_eval(windows), W.WINDOWS)
        self.assertEqual([i for group in W.GROUPS.values() for i in group], list(range(14)))
        self.assertEqual(set(W.PINS), set(W.WaterControls.ARMS))

    def test_verify_named_bytes_before_decoding(self):
        with TemporaryDirectory() as d:
            folder = Path(d)
            rows = [(f"ScreenShot{j:05d}", {}) for j in range(14)]
            digest = sha256()
            for j, (name, _) in enumerate(rows):
                b = bytes([j, j+1])
                (folder/(name+".png")).write_bytes(b)
                digest.update(name.encode("ascii")+sha256(b).digest())
            with patch.dict(W.PINS, Native=digest.hexdigest()):
                self.assertEqual(W.verified(folder, "Native", rows)[0], b"\x00\x01")
                for bad in (rows[:-1], rows[::-1], rows[:13]+[rows[0]]):
                    with self.assertRaises(ValueError):
                        W.verified(folder, "Native", bad)
                (folder/"ScreenShot00001.png").write_bytes(b"\x01\x03")
                with self.assertRaises(ValueError):
                    W.verified(folder, "Native", rows)

    @unittest.skipIf(np is None, "pixel diagnostics require NumPy")
    def test_repeat_sign_and_strict_threshold(self):
        a = np.full((3, 1, 5), 100, dtype=np.uint8)
        b = np.array([[[109, 90, 120, 108, 105]], [[109, 90, 120, 108, 105]],
                      [[109, 90, 80, 108, 104]]], dtype=np.uint8)
        self.assertEqual(W.measure(a, b)["consistent_percent"], {4: 60., 8: 40., 16: 0.})
        self.assertEqual(W.measure(a, b), W.measure(b, a))
        self.assertEqual(W.measure(a, a)["mean_abs"], 0.)
        self.assertNotIn("consistent_percent", W.measure(a[:1], b[:1]))
        for bad in (a[:1], a.reshape(3, 5), np.full(a.shape, np.nan)):
            with self.assertRaises(ValueError):
                W.measure(a, bad)

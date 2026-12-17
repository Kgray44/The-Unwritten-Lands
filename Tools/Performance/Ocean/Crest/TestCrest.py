import importlib.util
from io import BytesIO
import unittest
from unittest.mock import Mock

from . import Crest, Inspect, Support


class Trial(unittest.TestCase):
    def test_join_size_or_role_cannot_admit_any_other_package(self):
        fake = Mock()
        fake.stat.return_value.st_size = Crest.JOIN[0]
        fake.open.return_value = BytesIO(b"x"*Crest.JOIN[0])
        with self.assertRaisesRegex(ValueError, "hydrated package"):
            Crest.read_graph(fake, "outlet")
        fake.open.assert_not_called()
        with self.assertRaisesRegex(ValueError, "Changed water material"):
            Crest.read_graph(fake, "surf")

    def test_lace_identity_is_surf_only(self):
        fake = Mock()
        fake.stat.return_value.st_size = Crest.LACE[0]
        fake.open.return_value = BytesIO(b"x"*Crest.LACE[0])
        with self.assertRaisesRegex(ValueError, "hydrated package"):
            Crest.read_graph(fake, "outlet")
        fake.open.assert_not_called()
        with self.assertRaisesRegex(ValueError, "Changed water material"):
            Crest.read_graph(fake, "surf")

    def test_unchanged_jet_and_crest(self):
        wave, jet, crest = Crest.stock()
        self.assertEqual(Crest.variant(wave, "control"), wave)
        self.assertIn("float spread=.45*", jet)
        self.assertEqual(crest.count("sin("), 2)
        for arm, start in (("crest", len(jet)), ("extent", jet.index("float spread="))):
            code = Crest.variant(wave, arm)
            first = "[branch] if ("+Crest.GATES[arm]+") {\n        "
            left, rest = code.split(first)
            body, right = rest.split("\n        }", 1)
            self.assertEqual(body, (jet+crest)[start:])
            self.assertEqual(left+body+right, wave)
            self.assertIn("float wave=swashZ;", left)
            self.assertEqual(code.count("[branch]"), wave.count("[branch]")+1)
            with self.assertRaises(ValueError):
                Crest.variant(code, arm)
        for code, mode in ((wave, "guess"), (wave+" ", "crest"), (wave*2, "extent")):
            with self.assertRaises(ValueError):
                Crest.variant(code, mode)

    def test_preserve_tide(self):
        Crest.stock()
        from RiverMouth import displacement, surface, water_code
        creek = surface(displacement(), True)
        tail = water_code("TIDAL", "shift")
        for mode in Crest.ARMS:
            trial = Crest.variant(creek, mode)
            self.assertTrue(trial.endswith(creek[creek.index(tail):]))
            self.assertEqual(trial.count("if (RiverJet.b>0.)"), 2)
            self.assertIn("if (BeachUV.x<=-.69)", trial)

    @unittest.skipUnless(importlib.util.find_spec("numpy"), "float32 model requires NumPy")
    def test_flood_width(self):
        result = Support.measure()
        self.assertGreater(result["cases"], 2000000)
        self.assertGreater(result["exact_skips"], result["extent_skips"])
        self.assertGreater(result["live"], 0)
        with self.assertRaisesRegex(ValueError, "Clipped a live jet"):
            Support.measure(across_limit=5.27)

    def test_bounded_ir_paths(self):
        shader = """define void @main() {
  br i1 %3, label %4, label %5
; <label>:4
  %7 = call float @f(float %6) ; Sin(value)
  br label %5
; <label>:5
  ret void
}
"""
        self.assertEqual(Inspect.routes(shader), [(0, 2), (1, 4)])
        for bad in (shader.replace("br label %5", "br label %4"), shader.replace("ret void", "switch"),
                    shader.replace("; <label>:4", "; <label>:1")):
            with self.assertRaises(ValueError):
                Inspect.routes(bad)

"""Review only. Numerical replay lives in the independent MSVC harness."""
import hashlib
import subprocess
import unittest

from Tools.Performance.Meadow.RootSweep import Trial


class TestRootSweep(unittest.TestCase):
    def setUp(self):
        self.files = Trial.sources(Trial.ROOT)
        self.before = self.files[Trial.HEADER]

    def test_production_and_existing_test_are_pinned(self):
        for name, text in self.files.items():
            with self.subTest(name=name):
                raw = text.encode()
                self.assertEqual(text, Trial.checked(name, raw.replace(b"\n", b"\r\n")))
                with self.assertRaises(ValueError):
                    Trial.checked(name, raw+b" ")
        with self.assertRaises(ValueError):
            Trial.change(self.before.replace("-75", "-76"))

    def test_single_reviewed_header(self):
        output = Trial.change(self.before)
        self.assertEqual(hashlib.sha256(output.encode()).hexdigest(),
                         "e87e224b0ad3554f5cb1bd2dcd20d1ecd3510a42486d0b3faaac661a00c62784")
        patch = Trial.patch()
        self.assertEqual([line for line in patch.splitlines() if line.startswith(("--- ", "+++ "))],
                         ["--- a/"+Trial.HEADER, "+++ b/"+Trial.HEADER])
        subprocess.run(["git", "apply", "--check", "--whitespace=error", "-"], cwd=Trial.ROOT,
                       input=patch.encode(), check=True, timeout=10)

    def test_sampler_and_order_unchanged(self):
        after = Trial.change(self.before)
        self.assertEqual(after.count(Trial.GUARD), 2)
        self.assertIn("constexpr bool CheckX=true, CheckY=true, Diagonal=true;", after)
        interior = Trial.GUARD+"\n    if (!CheckX || !CheckY) return Gap;\n#endif\n"
        restored = after.replace(Trial.FILTER, "").replace(interior, "")
        for guard in ("CheckX", "CheckY", "Diagonal"):
            restored = restored.replace(f"if ({guard}) Cross(", "Cross(")
        self.assertEqual(restored, self.before)

    def test_diagnostic_cannot_produce_an_unguarded_timing_or_native_executable(self):
        for options in (dict(count=False), dict(stock_test=True)):
            with self.assertRaises(ValueError):
                Trial.build(None, "precise", comparison="unguarded", **options)


if __name__ == "__main__":
    unittest.main()

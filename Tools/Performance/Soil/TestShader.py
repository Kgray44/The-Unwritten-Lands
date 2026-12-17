"""Tests for source lineage and the bounded DXC control-flow check."""
import unittest

from . import Dxil
from .FineBands import GATE, REVIEWED, START, WEIGHT, faded
from .ShaderTrial import reconstruct, shader


class ShaderChecks(unittest.TestCase):
    def test_round_trip(self):
        for lineage in REVIEWED:
            source = reconstruct(lineage)
            result = faded(source.replace("\n", "\r\n"), lineage)
            self.assertEqual(result.count(WEIGHT), 1)
            self.assertLess(result.index("ddy("), result.index(GATE))
            self.assertLess(result.index(GATE), result.index("uint3 bits"))
            reverted = result.replace(START+WEIGHT+GATE, START)
            anchor = "    field[i] = z*visible;"
            self.assertEqual(reverted.replace(anchor, WEIGHT+anchor), source)
            self.assertIn("float2 loamSlope", shader(result))
            self.assertIn("float swashZ", shader(result))
            self.assertEqual("C = bedTilt;" in shader(result, True), lineage == "StreamDeposits")
            self.assertNotIn("float swashZ", shader(result, True))

    def test_fail_on_drift(self):
        for lineage in REVIEWED:
            source = reconstruct(lineage)
            for invalid in (source+source, faded(source, lineage), source.replace(".84,footprint", ".85,footprint"),
                            source.replace("loamDelta = 0.", "loamDelta = .1"),
                            source.replace("4.57;", ".1;"), source.replace("field[i]", "field[0]"),
                            source.replace("-slope", "1./slope")):
                with self.assertRaises(ValueError):
                    faded(invalid, lineage)
            for other in {"unknown", *REVIEWED} - {lineage}:
                with self.assertRaises(ValueError):
                    faded(source, other)

    def test_cfg(self):
        # Minimal DXIL-shaped text, not a shader execution or a DXC dependency.
        def triangle(n):
            return ("%1 = lshr i32 %0, 16\n%2 = lshr i32 %0, 15\n"*3)*n

        def gate(no):
            return ("%3 = fcmp fast oeq float %2, 0.000000e+00\n"
                    f"br i1 %3, label %9, label %{no}\n; <label>:{no}\n")

        header = "define void @main() {\n"
        tail = "ret void\n}\n"
        stock = header+triangle(4)+tail
        result = header+triangle(2)+gate(5)+triangle(1)+gate(7)+triangle(1)+"br label %9\n; <label>:9\n"+tail
        self.assertEqual(Dxil.inspect(stock, False, True)["path_lines"], {4: 25})
        self.assertEqual(Dxil.inspect(result, True, True)["path_lines"], {2: 15, 3: 23, 4: 30})
        for invalid in (stock, result.replace("oeq", "ogt"), result.replace("label %9", "label %5", 1),
                        result.replace(", 15", ", 16", 1), result.replace("ret void", "unreachable")):
            with self.assertRaises(ValueError):
                Dxil.inspect(invalid, True, True)


if __name__ == "__main__":
    unittest.main()

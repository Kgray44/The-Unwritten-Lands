"""Exercise parser failure modes without requiring the SDK."""
import unittest

from . import Dxil


class ShaderGraph(unittest.TestCase):
    def test_two_routes(self):
        ir = """define void @main() {
  br i1 %8, label %9, label %12, !dx.controlflow.hints !29
; <label>:9
  %10 = lshr i32 %2, 1
  %11 = call float @dx.op.unary.f32(i32 24, float %2)  ; Sqrt(value)
  br label %12
; <label>:12
  ret void
}
"""
        graph = Dxil.blocks(ir)
        self.assertEqual(sorted(Dxil.routes(graph)), [(2, 0, 0, 0), (5, 1, 1, 0)])
        with self.assertRaises(ValueError):
            Dxil.summarize(graph, "age")
        for bad in (ir.replace("label %12", "label %9"), ir.replace("label %12", "label %20"),
                    ir.replace("ret void", "unknown"), ir.replace(":12", ":9"),
                    ir.replace("br i1", "switch i1"), ir.replace("  ret void", "  ret void\n  ret void")):
            with self.assertRaises(ValueError):
                Dxil.routes(Dxil.blocks(bad))

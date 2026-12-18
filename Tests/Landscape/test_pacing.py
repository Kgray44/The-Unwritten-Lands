"""Offline interval parser tests. No Unreal or performance claims."""
from pathlib import Path
import sys
import unittest
from contextlib import redirect_stdout
from io import StringIO
from tempfile import TemporaryDirectory
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"/"Landscape"))
import Pacing as p
import Transforms


class TestTiming(unittest.TestCase):
    def test_diagnostic_retains_failed_contact(self):
        with TemporaryDirectory() as d:
            active=Path(d)/"fixture"
            active.write_text("LANDSCAPE trunk_hits=7/16 visual_bodies=0 stock_visible=0")
            output=StringIO()
            with patch.object(p,"matching_run"),patch.object(p,"paired",return_value=[[12.]*p.END]*2),redirect_stdout(output):
                with self.assertRaisesRegex(ValueError,"7/16"):
                    p.report(Path(d)/"stock",active,diagnostic=True)
            self.assertIn("overall stand",output.getvalue())

    def test_threshold(self):
        m=p.metrics([11]*98+[51,120])
        self.assertEqual((m["median"],m["p95"],m["p99"],m["maximum"]),(11,11,51,120))
        self.assertEqual((m["over33"],m["over50"],m["over100"]),(2,2,1))

    def test_scarp(self):
        omitted="LANDSCAPE scarp_probes=0 accepted=0 rejected=0"
        active="LANDSCAPE scarp_probes=5400 accepted=401 rejected=4999\\nLANDSCAPE batch=Scarp instances=401"
        p.check_scarp(omitted,True)
        p.check_scarp(active,False)
        for text,omit in ((active,True),(omitted,False),(active.replace("5400","5401"),False),
                          (active.replace("instances=401","instances=400"),False)):
            with self.assertRaises(ValueError):
                p.check_scarp(text,omit)

    def test_transforms(self):
        text=("GENESIS_GROVE SM_FirNanite count=8 placement_ms=2.\n"
              "LANDSCAPE transforms=Pine count=8 crc=3adfcb9a pso=0\n"
              "LANDSCAPE batch=Pine instances=8 bytes=1024 register_ms=0.7")
        self.assertEqual(Transforms.inventory(text),{"Pine":(8,"3adfcb9a")})
        for wrong in (text+text,text.replace("pso=0","pso=1"),text.replace("instances=8","instances=9"),
                      text.replace("count=8","count=9",1),text.replace("3adfcb9a","")):
            with self.assertRaises(ValueError):
                Transforms.inventory(wrong)

    def test_consecutive(self):
        rows=[f"LANDSCAPE timing frame={p.WARMUP+i} clock={1.+.03*i:.9f}" for i in range(p.END+1)]
        m=p.metrics(p.intervals("\n".join(rows)))
        self.assertEqual(m["n"],p.END)
        self.assertAlmostEqual(m["mean"],30.)
        for wrong in (rows[:-1],rows[:2]+rows[1:],rows[:4]+[rows[4].replace("1.120","1.030")]+rows[5:]):
            with self.assertRaises(ValueError):
                p.intervals("\n".join(wrong))

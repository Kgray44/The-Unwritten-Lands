"""Synthetic log rejection tests."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from contextlib import redirect_stdout
from io import StringIO
import Probes


def fixture(active):
    lines=[]
    for f in (26,365):
        if active and f==365:
            lines.append("LANDSCAPE alignment source=64 submitted=64 aligned=64 max_cm=0.000003 ms=0.3")
            lines+=["LANDSCAPE swap frame=155","LANDSCAPE trunk_hits=16/16 visual_bodies=0 stock_visible=0"]
        lines.append(f"LANDSCAPE source frame={f} count=64 visible={1-int(active and f==365)} visibility=1 pawn=1")
        for k in range(16):
            i=k*4
            lines.append(f"LANDSCAPE stem frame={f} sample={k} simple={i} reverse={i} sweep=1 shift_cm=0.00000 complex_default=1")
            lines.append(f"LANDSCAPE probe frame={f} sample={k} target={i} world={i} pawn={i} wide={i} "
                         f"component={i if not k else -4} body=1 item={i} start=0 world_cm=2.000 direct_cm=2.000")
    lines.append(f"LANDSCAPE walk END active={active} ready={active}")
    return "\n".join(lines)


class TestTrunks(unittest.TestCase):
    def test_unchanged(self):
        with TemporaryDirectory() as d,redirect_stdout(StringIO()):
            paths=[Path(d)/f"probe{i}" for i in range(2)]
            for i,path in enumerate(paths):
                path.write_text(fixture(i))
            Probes.check(*paths)
            for before,after in (("item=4 ","item=-1 "),("hits=16","hits=7"),
                                 ("body=1","body=0"),("pawn=20 ","pawn=-3 "),
                                 ("sweep=1","sweep=0"),("reverse=28 ","reverse=-1 "),
                                 ("shift_cm=0.","shift_cm=5."),("aligned=64","aligned=63")):
                paths[1].write_text(fixture(1).replace(before,after))
                with self.assertRaises(ValueError):
                    Probes.check(*paths)
            for i,path in enumerate(paths):
                path.write_text(fixture(i).replace("world=16 ","world=-2 "))
            with self.assertRaises(ValueError):
                Probes.check(*paths)

    def test_reject(self):
        for before,after in (("visible=0","visible=1"),("target=4 ","target=8 "),
                             ("frame=155","frame=365"),("visibility=1","visibility=0"),
                             ("sample=1 ","sample=0 "),("source frame=26","missing")):
            with self.assertRaises(ValueError):
                Probes.samples(fixture(1).replace(before,after),1)


if __name__=="__main__":
    unittest.main()

"""Exercise the ground-only diagnostic path using synthetic test frames."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from test_ground import walk, STOCK
from test_probes import fixture
import GroundAudit
import Pacing
import Probes
import Transforms


def sample(active):
    logs=fixture(0).splitlines()[:-1]
    batches=[f"LANDSCAPE transforms={name} count=2 crc=0013d366 pso=0" for name in GroundAudit.KINDS]
    if active:
        logs+=batches
    ticks=[f"LANDSCAPE timing frame={Pacing.WARMUP+i} clock={10.+.035*i:.9f}" for i in range(Pacing.END+1)]
    return "\n".join([STOCK.replace("7666","64"),*logs,*ticks,
                      walk(active).replace("7666","64"),
                      "LogInit: Command Line: -LandscapeTiming",
                      "LANDSCAPE scarp_probes=64 accepted=2 rejected=62"])


class TestGroundTrial(unittest.TestCase):
    def test_solid_stock(self):
        with TemporaryDirectory() as d,redirect_stdout(StringIO()):
            paths=[Path(d)/f"test{i}" for i in range(2)]
            for active,path in enumerate(paths):
                path.write_text(sample(active))
            Probes.check(*paths,ground=True)
            self.assertEqual(len(Transforms.inventory(sample(1),True)),18)
            self.assertEqual(len(Pacing.paired(*paths,ground=True)[1]),Pacing.END)
            with self.assertRaises(ValueError):
                Probes.check(*paths)
            with self.assertRaises(ValueError):
                Transforms.inventory(sample(1))
            with self.assertRaises(ValueError):
                Pacing.paired(*paths)
            with self.assertRaises(ValueError):
                Transforms.inventory(sample(1).replace("transforms=Fern","transforms=Fir"),True)
            for before,after in (("visible=1","visible=0"),("simple=8 ","simple=-2 "),
                                 ("hits=16","hits=7"),("bodies=0","bodies=1"),("sweep=1","sweep=0"),
                                 ("physical=1","physical=0"),("batch=Fern","batch=Pine")):
                paths[1].write_text(sample(1).replace(before,after))
                with self.subTest(before=before),self.assertRaises(ValueError):
                    Probes.check(*paths,ground=True)


if __name__=="__main__":
    unittest.main()

"""Synthetic receipts for the unchanged-canopy path. No engine results here."""
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"/"Landscape"))
import Compare
import Gallery
import GroundAudit
from test_compare import fixture


STOCK="""GENESIS_ISLAND digest=84a44bd3 vertices=66049 sample_ms=2
GENESIS_GROVE SM_FirNanite count=7666 placement_ms=3
WILDS_PERCH rocks=3000 decorativeBatches=0 trunks=7666
LogExit: Exiting."""
LAYER="""LANDSCAPE layer mixed=0 stock_visible=1 physical=1 trunks=7666 reef=0 bodies=0
LANDSCAPE ready trees=7666 total=36 groups=18 fog=1 work_ms=5"""
BATCHES="\n".join(f"LANDSCAPE batch={k} instances=2 bytes=256 register_ms=0.3" for k in GroundAudit.KINDS)


def walk(active):
    rows=[line.replace("stock_visible=0","stock_visible=1") for line in fixture(active)
          if not line.startswith(("LANDSCAPE swap","LANDSCAPE reef")) and
          not (line.startswith("LANDSCAPE shot=") and 189<=int(line[16:20])<=196)]
    if active:
        rows.extend((BATCHES,LAYER))
    return "\n".join(rows)


class TestGround(unittest.TestCase):
    def test_opening(self):
        early="\n".join(f"LANDSCAPE early kind={k} count=1 register_ms=0.1 elapsed_ms={t}.0"
                         for t,k in enumerate(GroundAudit.FIRST,1))
        start=early+"\n"+BATCHES+"\n"+LAYER
        GroundAudit.opening(start)
        for bad in (BATCHES,early+start,start.replace("count=1","count=3"),
                    start.replace("count=1","count=0"),start.replace("elapsed_ms=2.","elapsed_ms=9."),
                    start.replace("kind=Oat","kind=Fern"),BATCHES+early+LAYER,early+LAYER+BATCHES):
            with self.subTest(case=bad[:40]),self.assertRaises(ValueError):
                GroundAudit.opening(bad)

    def test_world(self):
        trial=STOCK.replace("decorativeBatches=0","decorativeBatches=18").replace(
            "LogExit",BATCHES+"\nLANDSCAPE reach drop_m=1.0\n"+LAYER+"\nLogExit")
        GroundAudit.check(trial,STOCK)
        for original,changed in (("84a44bd3","FFFFFFFF"),("7666","7667"),("physical=1","physical=0"),
                                 ("mixed=0","mixed=1"),("stock_visible=1","stock_visible=0"),
                                 ("reef=0","reef=1"),("bodies=0","bodies=1"),("reach","miss"),
                                 ("fog=1","fog=0"),("groups=18","groups=17"),("total=36","total=35"),
                                 ("Yarrow","Lyme"),("Scarp","Arch"),("rocks=3000","rocks=3001"),
                                 ("LogExit","Fatal error:")):
            with self.subTest(original=original),self.assertRaises(ValueError):
                GroundAudit.check(trial.replace(original,changed),STOCK)
        with self.assertRaises(ValueError):
            GroundAudit.check(trial,trial)

    def test_ground_and_mixed_are_distinct(self):
        with TemporaryDirectory() as d:
            log=Path(d)/"synthetic.log"
            sides=[]
            for active in (0,1):
                log.write_text(walk(active))
                sides.append(Compare.read(log,active,False,ground=True))
            self.assertEqual({k for _,k in Gallery.frames(*sides,None)},set(Compare.STILLS))
            with self.assertRaises(ValueError):
                Compare.read(log,1,False)
            issue=walk(1).replace("16/16","7/16")
            log.write_text(issue)
            with self.assertRaisesRegex(ValueError,"FAIL  7/16"):
                Compare.read(log,1,False,ground=True)
            self.assertTrue(Compare.read(log,1,False,visual_only=True,ground=True))
            self.assertIn("7/16",Compare.notice(issue,True))
            for bad in (issue+"\nLANDSCAPE reef=Arch",issue+"\nLANDSCAPE swap frame=193",
                        issue.replace("stock_visible=1","stock_visible=0"),"\n".join(fixture(1))):
                log.write_text(bad)
                with self.assertRaises(ValueError):
                    Compare.read(log,1,False,visual_only=True,ground=True)


if __name__=="__main__":
    unittest.main()

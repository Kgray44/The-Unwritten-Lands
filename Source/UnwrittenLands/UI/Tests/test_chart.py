import unittest
from WayfinderChartAudit import check


class ChartRouteTests(unittest.TestCase):
    @staticmethod
    def rows(steps, playing, door):
        return [f"WAYFINDER step={i} page={-1 if i in playing else 1} focus={-1 if i in playing else 0} "
                f"keyboard={int(i not in playing)} cursor={int(i not in playing)} pause={int(i not in playing | door)}"
                for i in steps]

    def test_atlas(self):
        rows = self.rows([0,20,1,40,37,38,39,*range(2,8),*range(21,26),*range(25,35),*range(8,18),41,42,18,19],
                         {37,38,8,9,10,*range(21,28)}, {0,20,1,40})
        rows += ["WAYFINDER ATLAS staleRegion=0 unsupportedVisible=0 restored=1",
                 "WAYFINDER ATLAS linked=1 wrongPlace=0 wrongWorld=0 wrongHash=0 wrongLeaf=0 unknown=0",
                 "WAYFINDER ATLAS cancelled=1 queuedCancel=1 queuedRetry=1",
                 "WAYFINDER ATLAS browseFirst=1 singleCentre=1 newEntries=0 tripUnchanged=1",
                 "WAYFINDER ATLAS readingSheet=1 centreClear=1 hintMoved=1",
                 "WAYFINDER ATLAS centredPin=1 surveyed=1 newEntries=0 selectionChanged=0",
                 "WAYFINDER PASS atlas, place note, walk, pan, instruments and release", "LogExit: Exiting."]
        data = "\n".join(rows)
        self.assertEqual(len(check(data,"atlas")), 11)
        for old, new in [("queuedRetry=1","queuedRetry=0"), ("wrongLeaf=0","wrongLeaf=1"),
                         ("browseFirst=1","browseFirst=0"), ("singleCentre=1","singleCentre=0"),
                         ("newEntries=0","newEntries=1"), ("tripUnchanged=1","tripUnchanged=0"),
                         ("readingSheet=1","readingSheet=0"), ("centreClear=1","centreClear=0"), ("hintMoved=1","hintMoved=0"),
                         ("unsupportedVisible=0","unsupportedVisible=1"), ("keyboard=1","keyboard=0"),
                         ("step=33","step=32"), ("pause=1","pause=0"), ("centredPin=1","centredPin=0"),
                         ("surveyed=1","surveyed=0"), ("newEntries=0","newEntries=1"), ("selectionChanged=0","selectionChanged=1")]:
            with self.assertRaises(ValueError):
                check(data.replace(old, new), "atlas")

    def test_restart(self):
        seq = [0,20,1,6,7,35,36]
        rows = self.rows(seq, set(), set(seq))
        rows += ["WAYFINDER ATLAS staleRegion=0 unsupportedVisible=0 restored=1",
                 "WAYFINDER PASS atlas restart, route and place note, linked print and release", "LogExit: Exiting."]
        self.assertEqual(len(check("\n".join(rows),"restart")), 2)
        with self.assertRaises(ValueError):
            check("\n".join(rows[:-1]),"restart")

    def test_preview(self):
        seq = [0, 1, 22, 26, *range(2, 10), 23, 24, 25, 42, *range(27, 32), 41, 32, 33, 43, 44, 45, *range(34, 40), 46, 47, 40]
        rows = self.rows(seq, {*range(1,10), *range(22,28),42}, {0})
        rows.append("WAYFINDER PROOF unsupportedVisible=0")
        for i in [0,0,0,1,1]:
            rows += [f"WAYFINDER PROOF begin={i} total=2", f"WAYFINDER PROOF shown={i} width=512 height=288 lens={1-i}"]
        rows += ["WAYFINDER PROOF rapidBack=1", "WAYFINDER PROOF begin=0 total=1",
                 "WAYFINDER PROOF shown=0 width=512 height=288 lens=1",
                 "WAYFINDER PROOF removedLastRow=1 emptyFilter=1",
                 "WAYFINDER PASS facing page, rapid return, original and release",
                 "LogExit: Exiting."]
        data = "\n".join(rows)
        self.assertEqual(len(check(data,"preview")),10)
        for old, new in [("width=512", "width=1024"), ("shown=1","shown=0"),
                         ("lens=0","lens=1"), ("rapidBack=1","rapidBack=0"), ("begin=0","begin=1"),
                         ("total=1","total=2"), ("removedLastRow=1","removedLastRow=0"),
                         ("unsupportedVisible=0","unsupportedVisible=1"), ("emptyFilter=1","emptyFilter=0"),
                         ("step=29", "step=28")]:
            with self.assertRaises(ValueError):
                check(data.replace(old,new), "preview")
        with self.assertRaises(ValueError):
            check("WAYFINDER PROOF begin=1 total=2\n" + data,"preview")

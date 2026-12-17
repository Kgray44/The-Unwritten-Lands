"""Check the print-only patch on exact UTF-8 sources, including non-ASCII lines."""
import unittest

from . import Proposal as p


class ChartProposal(unittest.TestCase):
    def test_only_reviewed_sites(self):
        result = p.proposal()
        self.assertEqual(result.count("--- a/"), 3)
        for name in p.PINS:
            original = (p.ROOT/p.UI/name).read_text(encoding="utf-8")
            changed = p.transform(name, original)
            with self.assertRaises(ValueError):
                p.transform(name, changed)
            with self.assertRaises(ValueError):
                p.transform(name, original+" ")
            for before, after in reversed(p.EDITS[name]):
                self.assertEqual(changed.count(after), 1)
                changed = changed.replace(after, before)
            self.assertEqual(changed, original)

    def test_after_final_draw_and_before_trimming(self):
        def updated(name):
            return p.transform(name, (p.ROOT/p.UI/name).read_text(encoding="utf-8"))
        draw = updated(p.DRAW)
        self.assertIn(p.FINAL+"\n#if WITH_EDITOR\n    if (MeterAudit.Enabled) MeterAudit.Stamp(GFrameCounter);", draw)
        self.assertEqual(draw.count("MeterAudit.Stamp"), 1)
        hud = updated(p.HUD)
        self.assertIn('ChartWindow.h"\n#endif\n#include "WayfinderHUD.generated.h"', hud)
        self.assertIn("FChartWindow MeterAudit;\n#endif", hud)
        review = updated(p.REVIEW)
        self.assertIn("ReviewTimes.RemoveAt(0,45);", review)
        self.assertIn("else ReviewTimes.Add(Dt*1000.);", review)
        self.assertIn("Conditions[] = {0,1,2, 1,2,0, 2,0,1}", review)
        self.assertLess(review.index("GENESIS_METER"), review.index("ReviewTimes.Sort()"))
        self.assertEqual(review.count("WAYFINDER profile="), 1)
        self.assertIn("GetNetMode() != NM_Standalone", review)

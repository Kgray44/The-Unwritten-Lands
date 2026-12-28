"""Source contracts: one grouped stack and fail-closed owner-supplied card. C++ proof separate."""
from pathlib import Path
import unittest
P=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Quartermaster/FieldStack.h"
class FieldStackSource(unittest.TestCase):
    def test_current_card_matches_exact_stock(self):
        s=P.read_text(encoding="utf8")
        for guard in ("Card.Revision!=S.Revision", "Card.Rows.size()!=S.Count",
                      "Card.Rows[I].Member!=S.Members[I]",
                      "FieldRowEligible(Card,Pick.Items[0])",
                      "FieldRowEligible(Card,Pending.Pick.Selection.Items[0])",
                      "Seen.Rows[I].Restriction==FieldRestriction::OtherOwner"):
            self.assertIn(guard,s)
    def test_random_draw_resolves_once_and_native_authority_remains_separate(self):
        s=P.read_text(encoding="utf8")
        self.assertEqual(s.count("RandomMembers(S,1,Seed,true)"),1)
        self.assertIn("if (Pending.Intent!=I) return Result::Conflict",s)
        self.assertIn("ConsumeMembers(S,Pick.Selection,true).Status",s)
        self.assertNotIn("SpawnActor",s)
        self.assertNotIn("AuthoredStock",s)
if __name__=="__main__": unittest.main()

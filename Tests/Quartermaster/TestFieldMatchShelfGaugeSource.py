"""Portable source/model contracts; actual C++ fixture execution is separate."""
from pathlib import Path
import math, unittest
ROOT=Path(__file__).resolve().parents[2]
P=ROOT/"Source/UnwrittenLands/Quartermaster"
class ReadingContracts(unittest.TestCase):
    def test_stock_and_unknown_remain_pure(self):
        s=(P/"FieldMatch.h").read_text()
        for key in ("SummarizeMembers(View,true)","!Counts.Valid","Card.Restricted!=Restricted",
                    "Card.Summary.Available!=Counts.Available-Restricted","!ValidHistoryFacts(Row.Facts)",
                    "static_cast<unsigned>(Row.Restriction)>static_cast<unsigned>(FieldRestriction::Unsuitable)",
                    "R.Restriction!=FieldRestriction::OtherOwner","!R.Eligible()",
                    "!(F.Known&KnownLength)","!(F.Known&KnownMoisture)","!(F.Known&KnownCondition)","!(F.Known&KnownMass)"):
            self.assertIn(key,s)
        self.assertLess(s.index("!Counts.Valid"),s.index("Matches.push_back"))
        for key in ("ConsumeMembers(","MoveMembers(","ResolveFieldPick(","SetFieldFavorite(","SpawnActor","Commit("):
            self.assertNotIn(key,s)
        self.assertIn("const FieldCard& Card",s)
        self.assertIn("std::sort(Matches.begin()",s)
        self.assertIn("A.Ref.Item<B.Ref.Item",s)
    def test_no_shelf_authority_or_invalid_float_conversion(self):
        s=(P/"ShelfGauge.h").read_text()
        self.assertIn("if (!ValidState()) return 0;",s)
        self.assertIn("std::floor(Gap(FarEnd))",s)
        self.assertIn("ValidState() && Pieces && Need",s)
        self.assertIn("Pieces<=96",s)
        self.assertNotIn("SpawnActor",s)
        self.assertNotIn("MoveMembers(",s)
    def test_reference_ranking(self):
        # Synthetic independent stable ranking model; no actual inventory.
        for preference in ("length","mass","moisture","condition","nearest"):
            for known in range(8):
                for protected in range(8):
                    for denied in range(8):
                        rows=[(i,10*(i+1)) for i in range(3)
                              if known>>i&1 and not (protected|denied)>>i&1]
                        score=lambda r: (-r[1] if preference in ("length","condition") else
                                          abs(r[1]-20) if preference=="nearest" else r[1],r[0])
                        if preference=="nearest":rows=[r for r in rows if r[0]!=1]
                        ordered=sorted(rows,key=score)
                        self.assertEqual(ordered,sorted(list(reversed(rows)),key=score))
                        self.assertTrue(all(not (protected|denied)>>i&1 and known>>i&1 for i,_ in ordered))
    def test_reference_clearance(self):
        for half in (525.,617.5,837.5):
            for turn in range(24):
                reach=160*abs(math.cos(turn*math.pi/12))+140*abs(math.sin(turn*math.pi/12))
                low,high=-reach-35,reach-35
                left,right=math.floor(half+low),math.floor(half-high)
                self.assertEqual(left,math.floor(half-(reach+35)))
                self.assertEqual(right,math.floor(half+(-reach+35)))
                self.assertEqual(left>=240,half+low>=240)
if __name__=="__main__":unittest.main()

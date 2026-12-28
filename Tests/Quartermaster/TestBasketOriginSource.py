from pathlib import Path
import unittest
class BasketOriginSource(unittest.TestCase):
    def test_read_only_and_freshness(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Quartermaster/BasketOrigin.h").read_text()
        for v in ("#include \"FieldStack.h\"","ValidBasketReading(Seen)","SummarizeMembers(View,true)","Ref.History==Used.History","It==Free.end()","Seen.Note!=Live.Note","X.GrainDegrees!=Y.GrainDegrees"):
            self.assertIn(v,s)
        for v in ("FieldCommands.h","ConsumeMembers(","Commit(","MoveMembers(","AuthoredStock","/Game/","D:/","C:/"):
            self.assertNotIn(v,s)
    def test_separate_relations(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Quartermaster/BasketOrigin.h").read_text()
        self.assertIn("Row.Tree!=Note.Tree : Row.Origin!=Note.Place",s)
        self.assertIn("A.Gap!=B.Gap",s)
if __name__=="__main__":unittest.main()

from pathlib import Path
import unittest
class DividerSource(unittest.TestCase):
    def test_exact_and_bounded(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Keystone/Dividers.h").read_text()
        for v in ("#include \"Measurements.h\"","Tick!=(Scale==Unit::Inches ? Inch : 32000)","Direct==nearest(Focus.Mark)","Walked==Pitch*Focus.Mark","if (!strip.Valid() || numerator< -limit","if (!strip.Valid()) return {}"):
            self.assertIn(v,s)
        for v in ("SpawnActor","MoveMembers(","Commit(","/Game/","D:/","C:/"):
            self.assertNotIn(v,s)
    def test_distinct_direct_and_repeated(self):
        s=(Path(__file__).resolve().parents[2]/"Tests/Keystone/Dividers.cpp").read_text()
        self.assertIn("1583*32000",s);self.assertIn("1584*32000",s);self.assertIn("!metric->Inside(metric->Walked)",s)
if __name__=="__main__":unittest.main()

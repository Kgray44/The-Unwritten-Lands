import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class AdaptiveMeshRouteInclude(unittest.TestCase):
    def test_no_global_route_level_shadow(self):
        route=(ROOT/"StudioRoute.h").read_text(encoding="utf8")
        text=(ROOT/"StudioAdaptiveMesh.h").read_text(encoding="utf8")
        self.assertIn("TCHAR Level[]",route)
        self.assertNotIn("std::uint8_t Level,std::size_t Limit",text)
        self.assertIn("std::uint8_t RequestedLevel,std::size_t Limit",text)
        self.assertIn("P.Cell[K]=RequestedLevel;",text)
        self.assertIn("if(Next>Limit){P.Cell[K]=Former;return false;}",text)
if __name__=="__main__": unittest.main()

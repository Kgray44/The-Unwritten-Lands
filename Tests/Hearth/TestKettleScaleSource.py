from pathlib import Path
import unittest
class TeaScaleSource(unittest.TestCase):
    def test_game_clock_and_display(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Hearth/KettleScale.h").read_text()
        for v in ("Now<Start","Duration!=60 && Duration!=180 && Duration!=300","std::clamp(Seconds,0,300)","((Seconds+59)/60)*60","Track(I*15)"):
            self.assertIn(v,s)
        for v in ("SpawnActor","MoveMembers(","Commit(","/Game/","D:/","C:/"):
            self.assertNotIn(v,s)
    def test_pure(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Hearth/KettleScale.h").read_text()
        self.assertEqual([x for x in s.splitlines() if x.startswith("#include")],["#include <algorithm>","#include <cmath>","#include <initializer_list>"])
if __name__=="__main__":unittest.main()

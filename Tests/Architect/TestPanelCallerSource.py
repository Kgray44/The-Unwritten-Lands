from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
SOURCE=(ROOT/"Source/UnwrittenLands/Homestead/HomeAssembly.cpp").read_text()
PANEL=SOURCE[SOURCE.index("else if (Panel(V))"):SOURCE.index("else if (V==K::Roof || V==K::Tent)")]

class PanelCaller(unittest.TestCase):
    def test_actual_shared_runtime_call(self):
        self.assertEqual(PANEL.count("Architect::Panel::Boards(V,PanelBoards)"),1)
        self.assertEqual(PANEL.count("Architect::Panel::TopHeader"),1)
        self.assertIn("Solid({0,0,Header.CentreZ},{Header.Depth,Header.Width,Header.Height})",PANEL)
        self.assertIn("Architect::Panel::DoorArch",PANEL)
        self.assertNotIn("PanelBoards(0,204,0,94)",PANEL)
    def test_preserves_native_leaf_glass_and_preview(self):
        self.assertIn("if (!P.Active) Solid({0,0,HomePhysics::DoorTop*.5}",PANEL)
        self.assertIn("Solid({0,0,158},{5,204,128});",PANEL)
        self.assertIn("if (Preview) return;",SOURCE)
        self.assertIn("Solid({0,Y,Low+H*.5},{14,W,H})",SOURCE)

if __name__=="__main__":
    unittest.main()

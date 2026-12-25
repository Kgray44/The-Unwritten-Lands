from pathlib import Path
import unittest

SRC = Path(__file__).resolve().parents[2] / "Source" / "UnwrittenLands"


class MotorFixtureSource(unittest.TestCase):
    def test_actual_owner_and_bounded_clock(self):
        text = (SRC / "Compass/MotorFixture.h").read_text(encoding="utf-8")
        for required in (
            '"../Engineering/WorkshopDrive.h"', "std::make_unique<Workbench>()",
            "W->Preview(G,W->View.Seen,Q)", "W->Submit(G,P.Key)",
            "W->Advance(G,StepSeconds)", "W->View.Inspect(Motor)",
            "1./120.", "Count>120", "Tick<TickLimit", "TickLimit=7200",
            "M.Balance(N)", "bool Reset(bool Confirmed)", "bool Close(bool Confirmed)",
        ):
            self.assertIn(required, text)
        for forbidden in ("GetWorld(", "SaveGame", "IFileManager", "FPlatformFile", "AIsland"):
            self.assertNotIn(forbidden, text)

    def test_native_route_is_not_analytic_preview(self):
        pages = (SRC / "UI/CompassManualPages.cpp").read_text(encoding="utf-8")
        widget = (SRC / "UI/CompassMotorSpecimen.cpp").read_text(encoding="utf-8")
        self.assertIn('TEXT("Workshop specimen")', pages)
        self.assertIn("if(Mode==4)", pages)
        self.assertIn("MotorSpecimen(P.Ink,P.Muted,P.Paper,P.Scale)", pages)
        for required in ("Fixture.Open(Mode,true)", "Fixture.Advance(Count)",
                         "Fixture.ToggleContact()", "Fixture.ToggleCrank()",
                         "Fixture.Reset(true)", "Fixture.Close(true)", "Fixture.Latest()",
                         "Private production workbench", "Memory only", "no idle advancement"):
            self.assertIn(required, widget)
        for forbidden in ("GetWorld(", "SaveGame", "FPlatformProcess", "Async("):
            self.assertNotIn(forbidden, widget)
        self.assertNotRegex(widget, r"\b(?:void|FReply)\s+Tick\s*\(")
        self.assertEqual(widget.count("SetCanTick(false)"), 2)


if __name__ == "__main__":
    unittest.main()

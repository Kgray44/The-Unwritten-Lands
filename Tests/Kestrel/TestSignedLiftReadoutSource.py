"""Independent source and sign-model checks. C++ and native execution remain separate."""
from pathlib import Path
import math
import unittest

K = Path(__file__).resolve().parents[2] / "Source/UnwrittenLands/Kestrel"

class SignedLiftReadout(unittest.TestCase):
    def test_existing_authority_produces_signed_lift(self):
        aero = (K / "Aero.h").read_text(encoding="utf8")
        caller = (K / "KestrelPractice.cpp").read_text(encoding="utf8")
        self.assertIn("F.LiftN=F.PressurePa*F.AreaM2*F.CL", aero)
        self.assertIn("LastLift=Proposal.Forces.LiftN;", caller)
        self.assertIn("Movement->Velocity.Z*.01,LastLift,LaunchIntent.Armed()", caller)
        # Positive pressure and area do not constrain the coefficient's sign.
        for coefficient in (-.85, -.5, 0., .15, 1.24):
            lift = 240. * 12. * coefficient
            self.assertEqual(math.copysign(1., lift), math.copysign(1., coefficient))

    def test_readout_preserves_observation_sign_and_invalid_guards(self):
        readout = (K / "FlightReadout.h").read_text(encoding="utf8")
        self.assertIn("!Air||!std::isfinite(Speed)||!std::isfinite(Vertical)||!std::isfinite(Lift)||Speed<0", readout)
        self.assertNotIn("Lift<0", readout)
        self.assertIn("Speed,Vertical,Lift};", readout)
        self.assertIn("!Armed||!ValidSession(S)", readout)
        self.assertIn("S.Mode==Phase::Folded", readout)
        self.assertNotIn("std::abs(Lift)", readout)
        self.assertNotIn("std::max(0.,Lift)", readout)

if __name__ == "__main__":
    unittest.main()

"""Strict deterministic Sleeve route only. No engine or saved samples."""
import math
import unittest

from . import Sleeve, LimbTrial


def fixture():
    lines = ["LogInit: Command Line: -SteeringAudit -StepReview -FootSurvey -LegAudit -Deterministic "
             "-fps=60 -OutletSaved -CoastShots -CheckLimbAdvance"]
    for first, t, idle in ((985, 6., 4.8), (303, 61.3, 60.1)):
        def emit(frame, text):
            prefix = "LogPython" if text.startswith("FORD ") else "LogTemp: Display"
            lines.append(f"[2026.01.01-00.00.00:000][{(first+frame)%1000:3d}]{prefix}: GENESIS_{text}")

        for i in range(3):
            emit(-72+i*15, f"FORD idle t={idle+.25*i:.4f} legs=2 speed=0.00")
        emit(0, f"FORD +W t={t:.4f} legs=2 speed=0.00")
        angle = 0.
        for tick in range(2, 27):
            axes = "1,1" if 8 <= tick <= 17 else "0,0" if tick == 18 else "1,0"
            if tick == 18:
                emit(tick, Sleeve.GAP)
            else:
                target = math.pi/4 if axes == "1,1" else 0.
                angle = target+(angle-target)*math.exp(-1./3.6)
            force = "1.000" if axes == "1,0" else "1.414"
            emit(tick, f"STEER axes={axes} direction={math.cos(angle):.4f},{math.sin(angle):.4f} "
                       f"strength={force} result={force}")
            if tick in (6, 14, 17, 26):
                action = {6: "+D", 14: "turn", 17: "-D", 26: "-W"}[tick]
                emit(tick, f"FORD {action} t={t+tick/60:.4f} legs=2 speed=430.00")
        emit(27, "AXIS_GAP held=0,0 pending=1.000,-0.000 chord=0")
    lines.extend(["[0][400]LogPython: GENESIS_FORD dry t=63.5000 legs=0 speed=0.00",
                  "GENESIS_LIMB_ADVANCE comparisons=7148 max_error_rad=0.000010000",
                  "GENESIS_FORD continuous=3574 peak_rad=0.168335",
                  "GENESIS_CONTACT_SURVEY PASS", "Log file closed,"])
    return "\n".join(lines)


class TestSleeve(unittest.TestCase):
    def test_wrapped_prefix_and_both_releases(self):
        log = fixture()
        self.assertIn("25 headings", Sleeve.check(log))
        self.assertIn("7148", LimbTrial.receipt(log))

    def test_removing_the_evidence_pair_can_leave_two_valid_short_arcs(self):
        log = "\n".join(line for line in fixture().splitlines()
                        if "chord=1" not in line and "STEER axes=0,0" not in line)
        self.assertIn("24 headings", Sleeve.FordReview.check(log))
        with self.assertRaises(ValueError):
            Sleeve.check(log)
        with self.assertRaises(ValueError):
            LimbTrial.receipt(log)

    def test_idle_dry_duplicate_and_misaligned_ticks(self):
        log = fixture()
        gap = next(line for line in log.splitlines() if "chord=1" in line)
        for bad in (log.replace("idle t=4.8000 legs=2", "idle t=4.8000 legs=0"),
                    log.replace("speed=0.00", "speed=1.00", 1), log.replace("legs=0", "legs=2"),
                    log.replace(gap, gap+"\n"+gap), log.replace(gap, gap.replace("[  3]", "[  4]")),
                    log.replace(gap+"\n", ""), log.replace("+D t=6.1000", "+D t=6.9000"),
                    log.replace("-fps=60", "-fps=60 -fps=30"), log.replace("Log file closed,", ""),
                    log.replace("-LegAudit", "-SurveyBaseline -LegAudit")):
            self.assertNotEqual(bad, log)
            with self.assertRaises(ValueError):
                Sleeve.check(bad)

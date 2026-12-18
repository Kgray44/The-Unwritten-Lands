"""Synthetic 076 survey records. No images, engine or captured data."""
import unittest

from . import FoamPair as P
from .TestSleeve import fixture as sleeve


def fixture(control=False, origin=897):
    # Reuse the independently generated steering samples, rebased to this
    # fixture's frame origin. The first receipt wraps from 999 to 000.
    motion = {}
    for line in sleeve().splitlines():
        if "GENESIS_STEER " in line or "GENESIS_AXIS_GAP " in line:
            frame = int(line.split("][")[1].split("]")[0])
            motion[frame] = motion.get(frame, []) + [line.split("]", 2)[2]]
    rows = []
    lines = ["LogInit: Command Line: -SteeringAudit -StepReview -FootSurvey -LegAudit -Deterministic "
             "-fps=60 -OutletSaved -CoastShots -benchmark -StreamFoamAudit" +
             (" -StreamFoamControl" if control else "")]

    def emit(tick, body):
        rows.append((tick, f"[0][{(origin+tick)%1000:3d}]{body}"))

    emit(0, "LogTemp: Display: GENESIS_FOAM_JOIN vertices=10")
    if not control:
        emit(1, "LogTemp: Display: GENESIS_FLECK id=3 t=2.0167 age=0.25 x=5 y=1 z=3 vx=60 vy=1 fade=0.5")
    number = 11 if control else 21
    for action, tick in (P.SHORT if control else P.FULL):
        legs = 0 if action in ("rock", "ford", "dry") else 2
        speed = 430 if action in ("turn", "-D", "-W") else 0
        emit(tick, f"LogPython: GENESIS_FORD {action} t={tick/60:.4f} legs={legs} speed={speed:.2f}")
        if action == "+W":
            # Both 25-sample steering arcs precede the next -W marker
            # in Sleeve's parser. Interleave below in frame order.
            base = 985 if tick == 360 else 303
            for j in range(2, 28):
                for event in motion.get((base+j) % 1000, []):
                    emit(tick+j, event)
        if action in ("rock", "idle", "turn", "side"):
            x = {"rock": 1, "idle": 2, "turn": 2, "side": 3}[action]
            emit(tick, f"LogPython: GENESIS_FOAM_VIEW {action} t={2+tick/60:.5f} x={x:.4f} y=-1.0000 "
                       f"z=7.0000 pitch=-12.00000 yaw=46.00000 fov=90.0000 control={int(control)}")
            emit(tick+1, f'LogCore: Display: Tracing Screenshot "ScreenShot{number}" taken with size: 800 x 600')
            number += 1
    if control:
        emit(660, "LogPython: GENESIS_FOAM_CONTROL PASS")
    else:
        emit(3810, "LogPython: GENESIS_FORD continuous=3574 peak_rad=0.168335")
    emit(tick, "LogPython: GENESIS_CONTACT_SURVEY PASS")
    emit(tick+2, "Log file closed,")
    lines.extend(line for _, line in sorted(rows, key=lambda row: row[0]))
    return "\n".join(lines)


class FoamPairTests(unittest.TestCase):
    def setUp(self):
        self.off = fixture(True)
        self.on = fixture()

    def reject(self, log, before, after, count=1):
        bad = log.replace(before, after, count)
        self.assertNotEqual(log, bad)
        with self.assertRaises(ValueError):
            P.check(bad if log == self.off else self.off, bad if log == self.on else self.on)

    def test_pair_including_frame_wrap_and_distinct_run_origins(self):
        self.assertIn("10 matched requests", P.check(self.off, self.on))
        self.assertIn("4 unpaired", P.check(self.off, fixture(origin=22)))

    def test_matched_world_time_and_lens(self):
        for a, b in (("t=3.70000", "t=3.95000"), ("t=3.70000", "t=3.70001"),
                     ("t=1.7000", "t=1.7500"), ("x=1.0000", "x=1.0020"),
                     ("yaw=46.00000", "yaw=nan"), ("fov=90.0000", "fov=180.0000"),
                     ("800 x 600", "801 x 600")):
            self.reject(self.off, a, b, -1)

    def test_missing_duplicate_or_delayed_receipt(self):
        receipt = next(line for line in self.off.splitlines() if "Tracing Screenshot" in line)
        view = next(line for line in self.off.splitlines() if "GENESIS_FOAM_VIEW" in line)
        for bad in ("", receipt+"\n"+receipt, receipt.replace("[  0]", "[  1]"),
                    receipt.replace("[  0]", "[999]")):
            self.reject(self.off, receipt, bad)
        self.reject(self.off, view+"\n"+receipt, receipt+"\n"+view)
        self.reject(self.off, view, view+"\n"+view)
        self.reject(self.off, "ScreenShot12", "ScreenShot11")
        self.reject(self.on, "ScreenShot34", "ScreenShot33")

    def test_missing_terminal_or_wrong_mode(self):
        self.reject(self.off, "GENESIS_FOAM_CONTROL PASS", "")
        self.reject(self.off, "control=1", "control=0")
        self.reject(self.off, "-StreamFoamControl", "")
        self.reject(self.on, "-FootSurvey", "-FootSurvey -FleckShower")
        self.reject(self.off, "-fps=60", "-fps=30")
        self.reject(self.on, "GENESIS_FLECK ", "")
        self.reject(self.on, "t=63.53333", "t=62.53333")
        self.reject(self.on, "Log file closed,", "")
        with self.assertRaises(ValueError):
            P.check(self.on, self.off)


if __name__ == "__main__":
    unittest.main()

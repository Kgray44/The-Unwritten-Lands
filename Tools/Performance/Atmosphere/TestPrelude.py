"""Run the proposed delay state against stand-ins. No UE import or real wait."""
import textwrap
from types import SimpleNamespace
import unittest

from . import Prelude as p
from .Opening import REQUIRED


class Point:
    def __init__(self, x=0.):
        self.x = x

    def __sub__(self, other):
        return Point(self.x - other.x)

    def length(self):
        return abs(self.x)


class TestPrelude(unittest.TestCase):
    def test_command(self):
        env = {}
        exec(p.SELECT, env)
        read = env["read_prelude"]
        required = " ".join(t for t in p.SELECT.replace('"', " ").split() if t.lower() in REQUIRED)
        self.assertEqual(set(required.lower().split()), REQUIRED)
        self.assertIsNone(read(required))
        control = required+" -CloudPrelude=0"
        self.assertEqual(read(control), 0)
        self.assertEqual(read(required+" -CloudPrelude=5"), 5)
        for extra in ("-CloudPrelude=5", "-CloudPrelude=0", "-HoldSun", "-CloudBudget", "-deterministic",
                      "-SoilArm=Loam", "-fps=30", "-CreekShots", "-CreekFlowPair", "-CreekFlowPair=0"):
            with self.assertRaises(RuntimeError):
                read(control+" "+extra)
        for secs in (None, 5):
            with self.assertRaises(ValueError):
                p.check_command(control, secs)

    def test_single_delay_no_pressed_keys(self):
        state = []
        system = SimpleNamespace(execute_console_command=lambda world, command, controller: state.append(command))
        local = SimpleNamespace(get_actor_location=Point, get_controller=lambda: None)
        env = dict(u=SimpleNamespace(log=lambda s: None, SystemLibrary=system), stage=0, now=8.,
                   time=SimpleNamespace(monotonic=lambda: env["now"]), ready=None, prelude=None,
                   scene_quality=lambda: [2]*5, host=object(), peer=object(), local=local, remote=object(),
                   start=Point(), there=Point(), here=Point(), state=state)
        code = ("def run():\n    global ready, after, stage\n    if stage == 0:\n" +
                textwrap.indent(textwrap.dedent(p.HOOK), "    ") +
                "        state.append('toggle')\n    stage += 1\n")
        exec(code, env)
        run = env["run"]
        run()
        self.assertEqual(state, ["toggle"])
        for seconds in (0, 5):
            state.clear()
            env.update(stage=0, prelude=seconds)
            run()
            if seconds:
                self.assertEqual(env["stage"], -1)
                self.assertEqual(state, ["Trace.Bookmark TempestReady"])
                self.assertEqual(env["after"], 13.)
                env.update(now=13.01, here=Point(2.))
                with self.assertRaises(RuntimeError):
                    run()
                env.update(here=Point())
                run()
            self.assertEqual(env["stage"], 1)
            self.assertEqual(state, ["Trace.Bookmark TempestReady", "Trace.Bookmark TempestInput", "toggle"])

    def test_receipts(self):
        good = ("GENESIS_PAIR joined actors\nGENESIS_PRELUDE ready delay=5\n"
                "GENESIS_PRELUDE input game=5.012000 wall=5.200000\nCapture started. CSV ID: private\n")
        report = p.receipt(good, 5)
        self.assertEqual(report["elapsed_wall_s"], 5.2)
        self.assertIsNone(report["trace_verified"])
        for arm, text in ((None, good), (0, good), (5, good+good), (5, good.replace("5.012", "4.999")),
                          (5, good.replace("5.012", "5.620")), (5, "Capture started. CSV ID: x\n"+good)):
            with self.assertRaises(ValueError):
                p.receipt(text, arm)


if __name__ == "__main__":
    unittest.main()

"""Acceptance and rejection checks for the field cable and two-stop log readers."""
import unittest
from copy import deepcopy
import RollRoute
import WorkshopWinch


def cable(case):
    events = []
    n = taps = 0
    for edge in RollRoute.route(case).split(","):
        frame, cmd = edge.split(":", 1)
        events.append(f'CsvExecCommand : {cmd}" [Frame {frame}]')
        name = cmd.split()[-1]
        if name.startswith("Bench"):
            events.append(f"BENCH_REVIEW command={name} accepted=1")
        if name == "BenchRollTap":
            taps += 1
        if name == "BenchRollUp" or (name == "BenchRollTap" and taps == 2):
            held = int(name == "BenchRollUp")
            events.append(f"CABLE_RELEASE id=732 age={held*.3} held={held} changed=1 spans=2")
        if name == "BenchRollRead":
            sel = n >= 4
            core = 2 if n == 5 and case == "bundle" else int(sel)
            first = (0, 90, 45, 48, 48, 48)[n]
            events.append(f"BENCH_ROLL id=732 rev={n+1} count={min(n,2)} installed={int(sel)} "
                          f"side={1 if sel else -1} core={core} first={first} slack={3 if n>=3 else 0} "
                          f"second={45 if n>=2 else 0} other=0")
            n += 1
    return "\n".join(events + ["LogExit: Exiting."])


class Trial(unittest.TestCase):
    def test_roll(self):
        for case in ("single", "bundle", "focus"):
            text = cable(case)
            RollRoute.verify(text, case)
            for before, after in [("id=732", "id=733"), ("age=0.0", "age=0.25"),
                                  ("changed=1", "changed=0"), ("count=2", "count=1"),
                                  ("accepted=1", "accepted=0"), ("LogExit: Exiting.", "crash")]:
                with self.subTest(case=case, mutation=before), self.assertRaises(ValueError):
                    RollRoute.verify(text.replace(before, after, 1), case)
        with self.assertRaises(ValueError):
            RollRoute.verify(cable("bundle").replace("core=2", "core=1"))
        with self.assertRaises(ValueError):
            RollRoute.verify(cable("single").replace("second=45", "second=46", 1), "single")
        with self.assertRaises(ValueError):
            RollRoute.verify(cable("focus") + "\nCABLE_RELEASE id=732 age=.4 held=1 changed=1 spans=2", "focus")

    def test_dual(self):
        cells = [dict(pack=1, joules=j) for j in (0, 470, 480)]
        trial = []
        for i, energy in enumerate((480, 330, 330, 275, 275, 275, 130, 130)):
            high = i in (1, 2, 6, 7)
            u, d = int(i in (1, 6)), int(i in (3, 4))
            h = .383 if high else 0.
            trial.append(dict(ids=",".join(map(str, range(1, 15))), binding=5, wires=13, joules=energy,
                              top=int(high), bed=int(not high), height=h, speed=0, amps=0, tension=39.22,
                              lift=4*9.80665*h, spin=h/.05, u=u, v=u, d=d, r=d))
        WorkshopWinch.verify_dual(cells, trial)
        for step, key, bad in ((4,"amps",.1), (4,"joules",274.9), (4,"spin",.01), (3,"bed",0),
                               (5,"v",1), (6,"height",0), (7,"binding",6), (7,"wires",12)):
            changed = deepcopy(trial)
            changed[step][key] = bad
            with self.subTest(step=step, key=key), self.assertRaises(ValueError):
                WorkshopWinch.verify_dual(cells, changed)


if __name__ == "__main__":
    unittest.main()

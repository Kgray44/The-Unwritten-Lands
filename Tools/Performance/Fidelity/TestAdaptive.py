"""Synthetic feedback replays, no user settings or UE session."""
from dataclasses import replace
import unittest

if __package__:
    from .Adaptive import Advisor, Tier, PROTECT
else:
    from Adaptive import Advisor, Tier, PROTECT


def load(**overrides):
    tier = Tier(1, 3, 4, locked=False)
    return dict(contexts={"forest"}, opted_in=True, trusted=True,
                controls=dict(clouds=tier, shadows=tier, reflections=tier),
                pass_ms=dict(shadows=4, clouds=.8, reflections=.5),
                rendered_ms=22, gpu_ms=20, cpu_ms=8) | overrides


def replay(frames):
    advisor = Advisor(60)
    return [(now, result) for now, args in frames if (result := advisor.observe(now, **args))]


def constant(**changes):
    return replay((t / 10, load(**changes)) for t in range(121))


class AdaptiveTests(unittest.TestCase):
    def test_default_off_locked_and_fixed_benchmark(self):
        self.assertFalse(constant(opted_in=False))
        self.assertFalse(constant(benchmark=True))
        self.assertFalse(constant(trusted=False))
        self.assertFalse(constant(controls={"clouds": Tier(0, 2, 4)}))
        self.assertFalse(constant(controls={"collision": Tier(0, 2, 4, False)}))
        self.assertFalse(constant(contexts=set()))
        self.assertFalse(constant(pass_ms={}))

    def test_context_and_recovery(self):
        self.assertEqual(constant()[0][1].control, "clouds")
        self.assertEqual(constant(contexts={"ridge"})[0][1].control, "shadows")
        self.assertEqual(constant(contexts={"forest", "storm"})[0][1].control, "reflections")
        self.assertFalse(constant(contexts={"forest", "storm", "ocean"}))
        for scene, protected in PROTECT.items():
            control = sorted(protected)[0]
            config = dict(contexts={scene}, pass_ms={control: .5},
                          controls={control: Tier(1, 2, 3, False)})
            self.assertFalse(constant(**config))
            t, restore = constant(**config, rendered_ms=16.7, gpu_ms=10)[0]
            self.assertEqual((t, restore.proposed), (8, 3))

    def test_never_cross_limits_when_replaying_suggestions(self):
        controls = {"clouds": Tier(1, 3, 3, False)}
        advisor = Advisor(60)
        changes = []
        for t in range(60):
            times = {} if t < 20 else dict(rendered_ms=12, gpu_ms=10)
            choice = advisor.observe(t, **load(controls=controls, **times))
            if choice:
                changes.append(choice.proposed)
                controls["clouds"] = replace(controls["clouds"], current=choice.proposed)
        self.assertEqual(changes, [2, 1, 2, 3])
        with self.assertRaises(ValueError):
            Tier(2, 0, 4)

    def test_invalid_and_cpu_dominated_windows(self):
        for ms in (float("nan"), None, 0, -2):
            self.assertFalse(constant(gpu_ms=ms))
        self.assertFalse(constant(cpu_ms=20))
        self.assertFalse(constant(rendered_ms=16.67))

    def test_no_chatter_or_single_hitch_response(self):
        self.assertFalse(replay((i / 10, load(gpu_ms=(15, 18)[i % 2])) for i in range(300)))
        self.assertFalse(replay((i / 10, load(gpu_ms=642 if i == 10 else 15)) for i in range(100)))
        self.assertFalse(replay((i / 10, load(contexts={"ridge" if i % 2 else "forest"}))
                                for i in range(300)))
        self.assertFalse(replay((i * 2, load()) for i in range(15)))

    def test_dwell_and_cooldown_by_elapsed_time(self):
        for cadence in (10, 30, 60, 120, 165):
            decisions = replay((i / cadence, load()) for i in range(12 * cadence + 1))
            self.assertEqual([t for t, _ in decisions], [2, 7, 12])
        decisions = replay((t / 10, load()) for t in range(121) if t % 3)
        self.assertTrue(all(b[0] - a[0] >= 5 for a, b in zip(decisions, decisions[1:])))
        self.assertGreaterEqual(len(decisions), 2)


if __name__ == "__main__":
    unittest.main()

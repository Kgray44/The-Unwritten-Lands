"""Replay required indirect channels with the existing O06/O08 budget."""
import re
from pathlib import Path
import unittest

from . import Budget
from .TestBudget import BASE, STRESS, ZERO, CHANGE, step
from ..Fidelity.Adaptive import Tier


def sample(replay, t, channels=(), *, context="meadow", allow=("shadows", "reflections"),
           recovery=False, **overrides):
    work = tuple(Budget.Work(i, 7, name, ZERO) for i, name in enumerate(channels, 1))
    args = dict(contexts={context}, controls={name: Tier(1, 2, 3, False) for name in allow},
                pass_ms={name: 8.-i for i, name in enumerate(allow)},
                transition={(name, 2, goal): CHANGE for name in allow for goal in (1, 3)})
    p = step(replay, t, work, BASE if recovery else STRESS, 16 if recovery else 24, **(args | overrides))
    if p.preserve != tuple(w.token for w in work):
        raise AssertionError("lost hard work")
    return p.quality


def decisions(channels=(), **kwargs):
    replay = Budget.Replay(7, 60)
    return [(t, q.control, q.proposed) for t in range(12)
            if (q := sample(replay, t, channels, **kwargs))]


class ReceiverBudget(unittest.TestCase):
    def test_all_channels_bound_to_cpp(self):
        path = Path(__file__).resolve().parents[3]/"Source/UnwrittenLands/Performance/Perception/Channels.h"
        enum, = re.findall(r"enum class EChannel : unsigned\s*\{([^}]+)\}", path.read_text())
        names = [n.strip() for n in enum.split(",")]
        self.assertEqual(names[-1], "Count")
        self.assertEqual(set(names[:-1]), Budget.CHANNELS)

    def test_hard_receivers_override_generic_scene(self):
        self.assertEqual(decisions(), [(2, "shadows", 1), (7, "shadows", 1)])
        self.assertEqual(decisions(("Shadow",))[0], (2, "reflections", 1))
        self.assertFalse(decisions(("Shadow", "Reflection")))
        for name in ("DistanceField", "RayScene", "Light"):
            self.assertFalse(decisions((name,)))
        self.assertFalse(decisions(("Indirect",), allow=("indirect_light",)))
        self.assertFalse(decisions(("Sky",), allow=("clouds",)))
        self.assertFalse(decisions(("shadow",)))
        self.assertFalse(decisions(("Unreviewed",)))

    def test_water_receivers_and_optional_alternative(self):
        water = ("reflections", "shadows", "water_detail")
        for context in ("ocean", "beach", "ford"):
            self.assertFalse(decisions(context=context, allow=water))
            self.assertEqual(decisions(context=context, allow=water+("grass_motion",))[0],
                             (2, "grass_motion", 1))
        self.assertFalse(decisions(context="ford", allow=("shore_detail", "spray")))

    def test_changes_require_new_dwell_and_keep_cooldown(self):
        r = Budget.Replay(7, 60)
        # A changing receiver at t=2 can't transfer earlier dwell to the new choice.
        options = [(), (), ("Shadow",), ("Shadow",), ("Shadow",)] + [()] * 6
        result = [(t, q.control) for t, hard in enumerate(options) if (q := sample(r, t, hard))]
        self.assertEqual(result, [(4, "reflections"), (9, "shadows")])

    def test_recovery_restores_salient_control_and_respects_locks(self):
        self.assertEqual(decisions(("Shadow",), recovery=True)[0], (8, "shadows", 3))
        locked = {"shadows": Tier(1, 2, 3, True)}
        self.assertFalse(decisions(("Shadow",), recovery=True, controls=locked))
        for mode in ("clean", "fixed", "disabled"):
            self.assertFalse(decisions(("Shadow",), mode=mode))

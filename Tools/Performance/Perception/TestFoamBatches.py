"""Synthetic checks for 077 fixed-step batch accounting."""
from unittest import TestCase
from . import FoamBatches as b


def sample(shower=False):
    actions = dict(b.ACTIONS) if shower else {}
    data = []
    for i in range(b.START, b.LAST+1):
        t = f"{i/60:.5f}"
        wet = f"{(i % 60)/60 if shower else 0.:.6f}"
        data.append(f"GENESIS_FOAM_BATCH t={t} wet={wet} probes=74")
        if i in actions:
            data.append(f"GENESIS_FLECK_WEATHER t={t} target={actions[i]} wet={wet}")
    return "\n".join(data)


def point(i, birth, end):
    return (f"GENESIS_FLECK id={i} t={end/60:.4f} age={(end-birth)/60:.4f}"
            " x=1.000 y=2.000 z=3.000 vx=4.000 vy=5.000 fade=0.100")


class BatchTests(TestCase):
    def test_exact_lattice(self):
        dry = sample()
        self.assertEqual(b.cadence(dry, False), [74]*3811)
        first, rest = dry.split("\n", 1)
        for bad in (rest, first+"\n"+dry, dry.replace("2.03333", "2.01667", 1),
                    dry.replace("74", "81", 1), dry.replace("wet=0.", "wet=1.", 1),
                    dry.replace("wet=0.", "wet=nan", 1), dry+"\nGENESIS_FOAM_BATCH bad"):
            with self.assertRaises(ValueError):
                b.cadence(bad, False)

    def test_interrupted_front(self):
        rain = sample(True)
        self.assertEqual(len(b.cadence(rain, True)), 3811)
        for before, after in (("target=mouth", "target=ford"), ("target=0.12 wet=0.5", "target=0.12 wet=0.6"),
                              ("t=28.00000 target=", "t=28.01667 target=")):
            changed = rain.replace(before, after)
            self.assertNotEqual(changed, rain)
            with self.assertRaises(ValueError):
                b.cadence(changed, True)
        with self.assertRaises(ValueError):
            b.cadence(sample(), True)

    def test_birth_and_disjoint_spans(self):
        # ID 1 remains live through an unsampled gap, ID 2 starts later.
        log = "\n".join((point(1, 121, 136), point(1, 121, 166), point(2, 130, 145)))
        limit = [4]*3811
        self.assertEqual(b.witnessed(log, limit), (2, 2+2*(45+15)))
        limit[140-121] = 3
        with self.assertRaises(ValueError):
            b.witnessed(log, limit)

    def test_reused_id_and_inconsistent_time(self):
        for invalid in (point(1, 121, 136), point(1, 122, 151), point(3, 120, 135),
                        point(4, 121, 138).replace("2.3000", "2.3010")):
            with self.assertRaises(ValueError):
                b.witnessed(point(1, 121, 136)+"\n"+invalid, [80]*3811)

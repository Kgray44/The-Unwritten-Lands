"""In-memory fixed-clock observations. No private logs, UE or disk fixtures."""
import unittest

from . import FordReturn as ford
from .TestSleeve import fixture as sleeve


def row(frame, event, python=False):
    tag = "LogPython" if python else "LogTemp: Display"
    return f"[0][{frame%1000:3d}]{tag}: GENESIS_{event}"


def tile(frame, key):
    prefix = f"tile={key}/-1 kept=3 "
    yield row(frame, "ROOTS "+prefix+"seated=1 narrowed=0 initial_cm=0.200 residual_cm=0.00000")
    if key == 1:
        yield row(frame, "GRASS_FIT "+prefix+"trimmed=1 removed=0 fringe=0 placement_us=42.30")


def fixture():
    island = row(0, "ISLAND digest=84252641 vertices=66049 sample_ms=1")
    lines = ["LogInit: Command Line: "+ford.COMMAND.replace("PORT", "1"),
             *tile(0, 1), *tile(0, 20), island,
             "LogPlayLevel: Creating play world package: "+ford.WORLD,
             "LogWorld: Bringing World "+ford.WORLD, island,
             "PIE: Play in editor total start time 0.1 seconds."]
    for i in range(1, 6):
        lines.extend(tile(i*6, i))
    lines.append(row(100, "RILL recipe (1166, 512.0, 84.0, 5)", True))
    for tick in range(121, 3932):
        frame = tick-ford.FORD+995
        stamp = f"{tick/60:.5f}"
        if tick == 1322:
            lines.extend(tile(frame, 10))
            lines.append(row(frame, "MEADOW eye=11695/-1715 tiles=4 batches=1 patches=3 lod_scale=0.70"))
        if tick == 1682:
            for i in range(1, 5):
                lines.extend(tile(frame, i))
        if tick == 1688:
            lines.extend(tile(frame, 5))
            lines.append(row(frame, "MEADOW eye=-562/-1828 tiles=5 batches=5 patches=15 lod_scale=0.70"))
        wet = f"{tick/5000:.6f}"
        lines.append(row(frame, f"FOAM_BATCH t={stamp} wet={wet} probes=74"))
        if tick in ford.WEATHER:
            lines.append(row(frame, f"FLECK_WEATHER t={stamp} target={ford.WEATHER[tick]} wet={wet}", True))
        if tick in ford.VIEWS:
            lines.append(row(frame, f"FOAM_VIEW {ford.VIEWS[tick]} t={stamp} control=0 hidden=0", True))
        if tick == 3930:
            lines.extend(sleeve().splitlines()[1:-1])
    lines.extend(["LogWorld: BeginTearingDown for "+ford.WORLD, "LogExit: Exiting.", "Log file closed,"])
    return "\n".join(lines)


class FordReturnTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.log = fixture()

    def reject(self, before, after):
        # Mutate the last occurrence, keeping the preview and initial fit intact.
        first, found, tail = self.log.rpartition(before)
        self.assertTrue(found)
        with self.assertRaises(ValueError):
            ford.parse(first+after+tail)

    def test_return_order_prefix_wrap_and_missing_cost(self):
        summary = ford.parse(self.log)
        self.assertEqual(summary["phase_keys"], [5, 1, 5])
        self.assertEqual((summary["sampled"], summary["unsampled"], summary["peak_keys"]), (1, 4, 4))
        self.assertEqual(summary["sampled_us"], 42.3)
        self.assertEqual((summary["unsampled_plants"], summary["ticks_without_fit"]), (12, 1))
        self.assertEqual(summary["sampled_ticks_over_1500us"], 0)
        records = summary["returns"]
        self.assertEqual([r["key"] for r in records], [(i, -1) for i in range(1, 6)])
        self.assertEqual([r["frame"] for r in records], [2]*4+[8])
        self.assertEqual(records[-1]["time_s"], 8/60)
        self.assertIsNone(records[-1]["placement_us"])

    def test_strict_printed_threshold_and_crlf(self):
        for value, count in (("1500.00", 0), ("1500.01", 1)):
            changed = self.log.replace("placement_us=42.30", "placement_us="+value).replace("\n", "\r\n")
            self.assertEqual(ford.parse(changed)["sampled_ticks_over_1500us"], count)

    def test_unclosed_mixed_or_incorrect_command(self):
        for old, new in (("Log file closed,", ""), ("-fps=60", "-fps=30"), ("-FleckShower", "-FleckCost"),
                         ("-benchmark", "-benchmark -FleckFaceCache"), ("-OutletSaved", "-OutletSaved -PairAudit"),
                         (ford.WORLD, ford.WORLD+"_2"), ("target=mouth", "target=ford"),
                         ("hidden=0", "hidden=1"), ("-LegAudit", "-SurveyBaseline")):
            self.reject(old, new)

    def test_preview_cannot_fill_missing_first_occurrence(self):
        self.reject("tile=5/-1", "tile=20/-1")
        self.reject("tile=5/-1", "tile=4/-1")
        self.reject("patches=15", "patches=14")
        self.reject("initial_cm=0.200", "initial_cm=0.210")
        self.reject("trimmed=1", "trimmed=0")
        self.reject("placement_us=42.30", "placement_us=nan")
        self.reject(list(tile(997, 1))[1], "")
        self.reject("GRASS_FIT tile=1/-1 kept=3", "GRASS_FIT tile=1/-1 kept=4")

    def test_brackets_and_burst(self):
        batch = next(x for x in self.log.splitlines() if "FOAM_BATCH t=28.03333" in x)
        for change in ("", batch+"\n"+batch, batch.replace("[997]", "[998]"),
                       batch.replace("28.03333", "28.03833")):
            self.reject(batch, change)
        self.reject("GENESIS_FLECK_WEATHER t=28.00000", "GENESIS_FLECK_WEATHER t=28.01667")
        self.reject(batch, next(tile(997, 5))+"\n"+batch)
        self.reject(next(tile(997, 4)), next(tile(996, 4)))


if __name__ == "__main__":
    unittest.main()

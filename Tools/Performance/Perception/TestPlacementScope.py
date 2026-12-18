"""Missing timing, empty return and capacity lower-bound fixtures."""
from dataclasses import replace
import unittest
from unittest.mock import patch

from . import PlacementScope as P
from .TestColumnReplay import fixture
from .TestColumnLog import fixture as archive


class Placement(unittest.TestCase):
    def test_selective_time_and_capacity(self):
        views = P.ColumnReplay.reconstruct(fixture())
        a,b = views[0].added[:2]
        pop = views[0].population | {a:153}
        views[0] = replace(views[0], population=pop)
        measured = {a:(153,1500000), b:(30,1500010)}
        r = P.summarize(views,measured)
        self.assertIsNone(r["total_placement_ns"])
        self.assertIsNone(r["saved_ns"])
        s = r["sites"][0]
        self.assertEqual(s["reported_over_1500us"],1)
        self.assertEqual(s["retained_input_capacity_floor_bytes"],(144*len(pop)+9)*96)
        self.assertEqual(s["plants_untimed"],30*(len(pop)-2))
        self.assertEqual(s["plants_timed"],183)
        self.assertEqual(s["reported_ns"],3000010)
        self.assertEqual(r["sites"][-1]["additions"],0)
        self.assertIsNone(r["sites"][-1]["slowest_reported_ns"])
        for bad in ({(80,80):(5,1)}, {a:(152,12)}):
            with self.assertRaises(ValueError):
                P.summarize(views,bad)

    def test_parse_timed_subset(self):
        # ColumnLog's producer fixture exercises the archive clock with
        # arbitrary grid keys. Only the stock-demand reconstruction is stubbed.
        from types import SimpleNamespace
        def poses(groups):
            return [SimpleNamespace(added=tuple(g["added"]), population=g["added"], name=str(i))
                    for i,g in enumerate(groups)]
        with patch.object(P.ColumnReplay,"reconstruct",poses):
            result = P.analyze(archive())
            self.assertEqual((result["additions"],result["timed"]),(81,55))
            self.assertEqual(result["reported_ns"],55*47500)
            with self.assertRaises(ValueError):
                P.analyze(archive().replace("placement_us=47.50","placement_us=nan",1))


if __name__ == "__main__":
    unittest.main()

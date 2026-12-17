"""Change-only observer fixtures. Multiple worlds may share the same name."""
import unittest

from . import CloudMips as m


def event(name, tick, resident=7, requested=7):
    return (f"view=L_Windward age=0.000 frame={tick} asset=/Engine/EngineSky/VolumetricClouds/"
            f"{name}.{name} valid=1 stream=1 resident={resident} requested={requested} max=9")


def log(*changes):
    records = []
    for tick in (1, 7):
        records.append(f"start view=L_Windward textures=5 frame={tick}")
        records.extend(event(name, tick) for name in sorted(m.TEXTURES))
    records.extend(changes)
    records.extend(["end view=L_Windward age=12.100"]*2)
    return "\n".join(m.PREFIX+row for row in records)


class CloudMips(unittest.TestCase):
    def test_shared_tick_and_missing_completion(self):
        request = event("T_CloudPattern", 187, 7, 9)
        full = event("T_CloudPattern", 199, 9, 9)
        report = m.read(log(request, request, full, full), True)
        asset = report["assets"]["T_CloudPattern"]
        self.assertEqual((asset["sampled_ticks"], asset["observed_tick_gap"]), (4, 12))
        self.assertIsNone(report["role_mapping"])
        self.assertIsNone(report["csv_row_offset"])
        self.assertNotIn("/Engine/", str(report))
        item = m.read(log(request), True)["assets"]["T_CloudPattern"]
        self.assertIsNone(item["observed_tick_gap"])
        self.assertIsNone(item["first_full_observation"])

    def test_diagnostics_cannot_pass_as_stock(self):
        self.assertIsNone(m.read("ordinary", False))
        with self.assertRaises(ValueError):
            m.read(log(), False)
        with self.assertRaises(ValueError):
            m.read("ordinary", True)

    def test_malformed_changes_and_incomplete_observers(self):
        for text in (log().rsplit("\n", 1)[0], log().replace("valid=1", "valid=0", 1),
                     log().replace("age=12.", "age=1.", 1), log().replace("textures=5", "textures=4"),
                     log(event("T_CloudMask", 5)), log(event("T_CloudMask", 8, 10, 10)),
                     log(event("T_CloudMask", 8), event("T_CloudMask", 8, 9, 9)),
                     log(event("Other", 8)), log().replace("T_CloudMask", "T_Profile_08")):
            with self.assertRaises(ValueError):
                m.read(text, True)


if __name__ == "__main__":
    unittest.main()

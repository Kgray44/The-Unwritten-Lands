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
    def test_use_all_command_prefixes_without_assigning_gpu_or_world(self):
        records = [(i*10, "Input.-key W") for i in range(11)]+[(110, "CsvProfile STOP")]

        def prefix(frame):
            return f"[2026.12.17-12.06.29:620][{frame:3d}]"

        commands = [prefix(i+10)+f'LogCsvProfiler: Display: CSVEvent "Cmd: {key}" [Frame {i}]'
                    for i, key in records]
        stamps = [prefix(value)+"LogTemp: Display: "+m.PREFIX+event("T_CloudMask", tick, n, 9)
                  for value, tick, n in ((54, 53, 7), (68, 68, 9), (69, 68, 9))]
        text = "\n".join(commands+stamps)
        mask = dict(first_full_request=53, first_full_observation=68)
        result = m.positions(text, records, mask)
        self.assertEqual(result["command_anchors"], 12)
        self.assertEqual(result["request_near_raw"], [44])
        self.assertEqual(result["resident_near_raw"], [58, 59])
        for bad in (text.replace(commands[1], ""), text.replace(prefix(40), prefix(42)),
                    text.replace(prefix(54), prefix(55)), text.replace(prefix(120), prefix(0))):
            self.assertIsNone(m.positions(bad, records, mask))
        self.assertIsNone(m.positions(text, records[:-1], mask))
        self.assertIsNone(m.positions(text, records, dict(mask, first_full_request=5))["request_near_raw"])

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

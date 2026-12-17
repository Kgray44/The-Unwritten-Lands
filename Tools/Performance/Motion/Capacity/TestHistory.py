"""In-memory numbered archive fixtures for peak-demand checks."""
import io
import json
from pathlib import Path
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from .History import LIMIT, inspect_log, scan


def report(peak, capacity=2048):
    return (f"LogTemp: Display: GENESIS_RAIN_COST view=PrivateWorld frames=120 peak_quads={peak} "
            f"capacity={capacity} mean_ms=0.0020 peak_ms=1.2000 submit_mean_ms=0.0010 "
            "submit_peak_ms=1.1000 ground=1 character=2")


def run(*rows, extra=""):
    return "\n".join([f"LogInit: Command Line: -PairAudit -RainAudit {extra}", *rows,
                      "GENESIS_PAIR PASS local listen server and remote client",
                      "LogExit: Exiting.", "Log file closed, fixture"])


def entry(name, body="", size=None):
    data = body.encode()
    return SimpleNamespace(name=name, is_file=lambda: True, is_symlink=lambda: False,
                           stat=lambda: SimpleNamespace(st_size=len(data) if size is None else size),
                           open=lambda mode: io.BytesIO(data))


def archive(*entries):
    with patch.object(Path, "iterdir", return_value=iter(entries)):
        return scan("fixture")


class HistoryTests(unittest.TestCase):
    def test_follow_up_is_disjoint(self):
        files = [entry(f"{n:03d}-Pair.log", run(report(n))) for n in (37, 38, 39, 40, 41)]
        with patch.object(Path, "iterdir", return_value=files):
            self.assertEqual(scan("fixture", True)["eligible"],
                             dict(logs=3, peak_quads=40, above_1535=0))
            self.assertEqual(scan("fixture")["eligible"],
                             dict(logs=1, peak_quads=37, above_1535=0))

    def test_interleaved_streams_contribute_one_maximum_per_file(self):
        result = archive(entry("024-Private.log", run(report(900), report(1536), report(1000),
                                                       report(1536), extra="-FaceShots")),
                         entry("037-B.log", run(report(1535))),
                         entry("026-C.log", run(report(999), "Tracing Screenshot")),
                         entry("027-D.log", run(report(0))))
        self.assertEqual(result["eligible"], dict(logs=4, peak_quads=1536, above_1535=1))
        self.assertEqual(result["screenshots"], dict(logs=2, peak_quads=1536, above_1535=1))
        self.assertEqual(result["no_screenshot_marker"], dict(logs=2, peak_quads=1535, above_1535=0))
        for token in ("Private", "fixture", "mean_ms", "frames", "FaceShots"):
            self.assertNotIn(token, json.dumps(result))

    def test_exclusions_overlap_and_never_imply_zero_demand(self):
        result = archive(entry("024-a.log", run(report(55, 64), report(1600), extra="-RainSmallMesh")),
                         entry("025-b.log", run(report(2048), "LogPython: Error: fixture", "GENESIS_RILL FAIL")),
                         entry("026-c.log", run(report(1700)).replace("PAIR PASS", "RAIN_DIAL PASS")),
                         entry("027-d.log", run(report(1900), "GENESIS_REVIEW YIELD")),
                         entry("028-e.log", run(report(1700))+"\nadditional session"))
        self.assertEqual(result["files"]["excluded"], 5)
        self.assertEqual(result["eligible"], dict(logs=0, peak_quads=None, above_1535=0))
        self.assertEqual(result["exclusion_counts_overlap"], dict(
            small_mesh=1, other_capacity=1, fault=1, failed_or_yielded=2,
            missing_or_ambiguous_route=1, unclean_exit=1))

    def test_bad_record_invalidates_file(self):
        for row in (report(3000), report(-1), report(10).replace("frames=120", "frames=0"),
                    report(10).replace("peak_quads=", "peak_quads=3 peak_quads="),
                    report(10).split(" peak_ms=")[0]):
            with self.subTest(row=row):
                self.assertIn("malformed_report", inspect_log(run(report(1400), row))[0])
        self.assertIn("other_capacity", inspect_log(run(report(1500, 4096)))[0])
        self.assertIn("small_mesh", inspect_log(run(report(1), extra="-RainSmallMesh"))[0])

    def test_archive_bounds(self):
        result = archive(entry("023-A.log"), entry("038-A.log"), entry("024-A.log.bak"),
                         entry("024-A.log", run(report(1900)), size=LIMIT), entry("025-A.log"))
        self.assertEqual(result["files"], dict(matched=2, skipped_size_or_type=1,
                                               no_reports=1, with_reports=0, excluded=0))
        with self.assertRaises(ValueError):
            archive(*(entry(f"024-{n}.log") for n in range(301)))


if __name__ == "__main__":
    unittest.main()

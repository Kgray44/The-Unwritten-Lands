"""Small replay fixtures. For private captures run PlayPressure with root and label."""
import hashlib
import unittest

from .Adaptive import Tier
from . import PlayPressure as P


def fixture(route="boot"):
    total, _, _ = P.PlayPlan.plan(route)
    scene = dict(route=route, policy="normal", source_sha="fixture", capture_id="test",
                 controls={P.RT_MODE: "0"}, checks={"issues": []}, ac=True,
                 eye=[(0, 0, 1, 1, 0, 0, 0, 0, 1)] * total,
                 timing=dict(raw_frames=total, target_hz=60, frame_ms=[33.] * total,
                             active=dict(begin_raw=P.PlayEvidence.BEGIN[route], end_exclusive=total)))
    sample = dict.fromkeys(P.KEYS, 0.)
    sample.update(dict.fromkeys(P.THREADS, 5.))
    sample.update({"GPUTime": 30., "MemoryFreeMB": 6000., P.LOCAL[0]: 3200., P.LOCAL[1]: 8000.,
                   P.STREAM[1]: 100., P.COST["clouds"]: 1., P.COST["shadows"]: 4.,
                   "Exclusive/GameThread/EventWait": 28.})
    return scene, [sample.copy() for _ in range(total)]


APPROVED = dict(opted_in=True, contexts=("forest",),
                controls={k: Tier(1, 3, 4, False) for k in ("shadows", "clouds")})


class PressureTests(unittest.TestCase):
    def test_default_off_unverified_and_fixed(self):
        scene, rows = fixture()
        self.assertFalse(P.analyze(scene, rows)["recommendations"])
        unknown = APPROVED | dict(contexts=("unknown",))
        self.assertEqual(P.analyze(scene, rows, **unknown)["eligible_rows"], 0)
        scene["controls"][P.RT_MODE] = "1"
        self.assertFalse(P.analyze(scene, rows, **APPROVED)["recommendations"])
        scene["controls"].clear()
        hold = P.analyze(scene, rows, **APPROVED)
        self.assertIn("unverified_render_wait_mode", hold["holds"])
        self.assertEqual(hold["eligible_rows"], 0)
        loop = P.analyze(*fixture("loop"), **APPROVED)
        self.assertIn("fixed_benchmark", loop["holds"])
        self.assertFalse(loop["recommendations"])

    def test_sustained_only_and_no_double_subtraction(self):
        scene, rows = fixture()
        choices = P.analyze(scene, rows, **APPROVED)["recommendations"]
        self.assertEqual([(c["control"], c["proposed"]) for c in choices], [("clouds", 2)])
        self.assertEqual(APPROVED["controls"]["clouds"].current, 3)
        for row in rows:
            row["RenderThreadTime"] = 29.
            row["RenderThreadIdle/Total"] = 28.
        blocked = P.analyze(scene, rows, **APPROVED)
        self.assertEqual(blocked["coincident_rows"]["thread_gpu_overlap"], 352)
        self.assertFalse(blocked["recommendations"])

    def test_missing_counters_memory_and_streaming(self):
        for key, value, why in ((P.THREADS[2], None, "missing_thread_or_gpu"),
                                ("GPUTime", 0, "missing_thread_or_gpu"),
                                ("MemoryFreeMB", 512, "low_or_unknown_free_ram"),
                                (P.LOCAL[1], 0, "local_memory_or_unknown"),
                                (P.LOCAL[0], 7600, "local_memory_or_unknown"),
                                (P.STREAM[0], 3, "streaming"),
                                (P.STREAM[1], 92, "streaming"),
                                (P.STREAM[2], None, "missing_stream_or_compile"),
                                (P.COMPILE[2], 1, "pso_activity")):
            with self.subTest(key=key):
                scene, rows = fixture()
                for row in rows:
                    row[key] = value
                result = P.analyze(scene, rows, **APPROVED)
                self.assertEqual(result["coincident_rows"][why], 352)
                self.assertFalse(result["recommendations"])

    def test_spikes_motion_and_settling_break_dwell(self):
        scene, rows = fixture()
        scene["timing"]["frame_ms"][42] = 230.
        scene["eye"][218] = (0, 0, 0, 0, 1, 0, 0, 0, 1)
        scene["eye"][320] = (100, 0, 0, 1, 0, 0, 0, 0, 1)
        result = P.analyze(scene, rows, **APPROVED)
        counts = result["coincident_rows"]
        self.assertEqual((counts["long_or_outlier_interval"], counts["view_turn"],
                          counts["view_jump"], counts["sprint_turn_or_camera_switch"]), (1, 2, 2, 101))
        self.assertGreater(counts["settling"], 0)
        self.assertFalse(result["recommendations"])

    def test_bind_reopened_late_header_and_clock(self):
        data = (b"EVENTS,FrameTime\n,33\n,34,30\nEVENTS,FrameTime,GPUTime\n"
                b"[HasHeaderRowAtEnd],1\n")
        scene = dict(trace_sha=hashlib.sha256(data).hexdigest(), timing=dict(frame_ms=[33., 34.]))
        self.assertEqual(P._rows(data, scene), [{"GPUTime": None}, {"GPUTime": 30.}])
        with self.assertRaisesRegex(ValueError, "Changed capture"):
            P._rows(data+b"\n", scene)
        scene["timing"]["frame_ms"].reverse()
        with self.assertRaisesRegex(ValueError, "clock"):
            P._rows(data, scene)


if __name__ == "__main__":
    unittest.main()

"""Run python -B Tools/TestFaceAudit.py. All CSV input stays in memory."""

from io import StringIO
import json
from pathlib import Path
import unittest
from unittest.mock import patch

if __package__:
    from . import FaceAudit as faces
else:
    import FaceAudit as faces


def trial(flags="-ShoreWalk", settings=None, gpu=4, resolution=100, cloud=".2", limit=0):
    keys = (*faces.FrameAudit.CONTEXT, *faces.METADATA)
    metadata = ",".join(f"[{key}],example" for key in keys)
    csv = (
        "EVENTS,FrameTime,GPUTime,DynamicResolutionPercentage\n"
        ",16,4,100\n"
        f",16,{gpu},{resolution},.1,{cloud},0\n"
        f",16,{gpu},{resolution},.2,{cloud},.4\n"
        ",16,4,100\n"
        "EVENTS,FrameTime,GPUTime,DynamicResolutionPercentage,GPU/Lights,GPU/VolumetricCloud,GPU/SingleLayerWater\n"
        f"[HasHeaderRowAtEnd],1,{metadata},[csvmaxfilebytesreached],{limit},"
        f"[loginid],private,[commandline],private {flags}\n"
    )
    with patch.object(Path, "open", return_value=StringIO(csv)):
        return faces.read_profile("test.csv", 1, {} if settings is None else settings)


class FaceAuditTests(unittest.TestCase):
    def test_passes_and_privacy(self):
        a = trial()
        self.assertNotIn("private", json.dumps(a))
        self.assertIn("internal_resolution", a["missing"])
        self.assertIn("output_resolution", a["missing"])
        self.assertEqual(a["partial_scopes"], ["GPU/SingleLayerWater"])
        self.assertEqual(a["active_gpu_passes_ms"]["GPU/Lights"]["p95"], .2)
        self.assertEqual(a["active_gpu_passes_ms"]["GPU/VolumetricCloud"]["n"], 2)
        self.assertIsNone(a["active_gpu_passes_ms"]["GPU/Fog"])

    def test_incomplete_with_descriptive_deltas(self):
        a = trial(settings={"seed": 0, "power": "unknown", "frame_generation": False})
        self.assertNotIn("seed", a["missing"])
        self.assertNotIn("frame_generation", a["missing"])
        self.assertIn("power", a["missing"])
        result = faces.compare(a, trial(gpu=5))
        self.assertEqual(result["status"], "incomplete_controls")
        self.assertEqual(result["observed_delta_ms"]["GPUTime"]["median"], 1)
        self.assertIsNone(result["observed_delta_ms"]["GPU/Fog"])

    def test_declared_match_and_changed_controls(self):
        settings = dict.fromkeys(faces.SETTINGS, "measured")
        a = trial(settings=settings)
        self.assertEqual(faces.compare(a, a)["status"], "recorded_controls_agree")
        b = trial(settings={**settings, "preset": "High"}, resolution=85)
        self.assertEqual(faces.compare(a, b)["different"], ["DynamicResolutionPercentage", "preset"])

    def test_flags_and_shared_renderer(self):
        self.assertIn("flags", faces.compare(trial(), trial("-ShoreWalk -WindTest"))["different"])
        self.assertIn("flags", faces.compare(trial(), trial("-ShoreWalk -GoldenTrial"))["different"])
        pair = trial("-PairAudit")
        self.assertIsNone(pair["times_ms"]["RenderThreadTime"])
        self.assertNotIn("observed_delta_ms", faces.compare(trial(), pair))

    def test_invalid_input(self):
        for kwargs in (dict(limit=1), dict(flags="-CoastShots"), dict(flags="-FaceShots"),
                       dict(cloud="NaN"), dict(cloud="-1")):
            with self.subTest(kwargs=kwargs), self.assertRaises(ValueError):
                trial(**kwargs)


if __name__ == "__main__":
    unittest.main()

"""Synthetic parser regressions. These fixtures are NOT native evidence."""
import unittest
from BermudaOpticalCaptureEvidence import inspect_records, PHASES

TARGET = "94a465dc48bd2807"


def fixture():
    lines = []
    sizes = {}
    for phase in PHASES:
        wind = "3.000000,1.000000" if phase.startswith("Breeze") else "0.000000,0.000000"
        for sample in range(3):
            frame = 100+len(sizes)*10
            size = 10000+len(sizes)
            sizes[phase+str(sample)] = size
            lines.append(f"STUDIO_BERMUDA_OPTICAL_FRAME id={TARGET} phase={phase} sample={sample} frame={frame} wind_mps={wind} mpc_mps={wind} drift_cm=0.000000 angle_deg=0.000004 fov=65.000000 light=0,1 actual_shader_ready=1")
            lines.append(f"STUDIO_BERMUDA_OPTICAL_FRAME_COMMITTED id={TARGET} phase={phase} sample={sample} request_frame={frame} complete_frame={frame+2} bytes={size} fov=65.000000 wind_mps={wind} mpc_mps={wind} actual_owner_held=1")
    lines += ["STUDIO_BERMUDA_OPTICAL_RESTORE wind=6.000000,2.000000",f"STUDIO_BERMUDA_OPTICAL_CAPTURE PASS id={TARGET}"]
    return lines, sizes


class CaptureCommit(unittest.TestCase):
    def test_complete(self):
        lines, sizes = fixture()
        result = inspect_records("\n".join(lines), sizes, TARGET)
        self.assertTrue(result["owner_restored_after_final_commit"])
        self.assertFalse(result["optical_semantic_motion"])
        self.assertEqual(len(result["actual_capture_commits"]), 12)

    def test_restore_before_final_commit(self):
        lines, sizes = fixture()
        lines[-3], lines[-2] = lines[-2], lines[-3]
        with self.assertRaises(ValueError):
            inspect_records("\n".join(lines), sizes, TARGET)

    def test_missing_commit(self):
        lines, sizes = fixture()
        del lines[-3]
        with self.assertRaises(ValueError):
            inspect_records("\n".join(lines), sizes, TARGET)

    def test_postwrite_lens_changed(self):
        lines, sizes = fixture()
        lines[-3] = lines[-3].replace("fov=65.000000", "fov=90.000000")
        with self.assertRaises(ValueError):
            inspect_records("\n".join(lines), sizes, TARGET)

    def test_postwrite_wind_changed(self):
        lines, sizes = fixture()
        lines[-3] = lines[-3].replace("3.000000,1.000000","6.000000,2.000000")
        with self.assertRaises(ValueError):
            inspect_records("\n".join(lines), sizes, TARGET)

    def test_actual_bytes_changed(self):
        lines, sizes = fixture()
        sizes["BreezeB2"] -= 1
        with self.assertRaises(ValueError):
            inspect_records("\n".join(lines), sizes, TARGET)


if __name__=="__main__":
    unittest.main()

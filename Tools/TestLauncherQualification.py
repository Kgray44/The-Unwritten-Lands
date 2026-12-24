from pathlib import Path
import tempfile,unittest,sys
import LauncherQualification as Q
class LauncherTests(unittest.TestCase):
    def test_non_ascii_is_rejected_before_windows_parser(self):
        with tempfile.TemporaryDirectory() as tmp:
            bad=Path(tmp)/"bad.ps1";bad.write_text('Write-Host "a\u2014b"',encoding="utf8")
            with self.assertRaises(RuntimeError):Q.ascii_bytes(bad)
    def test_source_launchers_and_actual_windows_parser(self):
        root=Path(__file__).parent
        self.assertIn("exit /b 1",Q.ascii_bytes(root/"PlayLanternPreview.cmd"))
        Q.ascii_bytes(root/"PlayLanternPreview.ps1")
        if sys.platform=="win32":Q.parse_ps(root/"PlayLanternPreview.ps1")

"""Run the portable book through distinct processes, with a disposable test record."""
from pathlib import Path
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1]).resolve(strict=True)
with tempfile.TemporaryDirectory(prefix="headway-") as folder:
    path = Path(folder) / "test.book"
    for phase in ("ford", "restart", "mill", "return", "verify", "compare"):
        subprocess.run([exe, phase, path], check=True)
    if len(sys.argv) == 3:
        paired = Path(sys.argv[2]).resolve(strict=True)
        for phase in ("ford", "mill", "return", "verify"):
            subprocess.run([paired, phase, path.with_suffix(".paired")], check=True)

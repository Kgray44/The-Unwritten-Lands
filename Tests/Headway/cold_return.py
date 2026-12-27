"""Run the portable book through distinct processes, with a disposable test record."""
from pathlib import Path
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1]).resolve(strict=True)
with tempfile.TemporaryDirectory(prefix="headway-") as folder:
    path = Path(folder) / "test.book"
    for phase in ("ford", "restart", "mill", "return", "verify"):
        subprocess.run([exe, phase, path], check=True)

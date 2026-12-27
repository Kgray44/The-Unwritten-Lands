"""Two synthetic PNG controls in a disposable directory, no player files."""
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib


def chunk(key, data):
    return struct.pack(">I", len(data)) + key + data + struct.pack(">I", zlib.crc32(key + data))


def fixture(pixel):
    header = struct.pack(">2I5B", 1280, 720, 8, 2, 0, 0, 0)
    scanlines = (b"\0" + pixel * 1280) * 720
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
            + chunk(b"IDAT", zlib.compress(scanlines)) + chunk(b"IEND", b""))


if __name__ == "__main__":
    media, guard = (Path(arg).resolve(strict=True) for arg in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix="headway-media-") as directory:
        root = Path(directory)
        first = root / "ScreenShot00001.png"
        last = root / "ScreenShot00002.png"
        original = fixture(b"\x22\x33\x44")
        latest = fixture(b"\x44\x33\x22")
        first.write_bytes(original)
        last.write_bytes(latest)
        subprocess.run([guard, first], cwd=root, check=True)
        subprocess.run([media, "save"], cwd=root, check=True)
        saved = (root / "fixture.book").read_bytes()
        first.unlink()
        subprocess.run([media, "missing"], cwd=root, check=True)
        first.write_bytes(latest)
        subprocess.run([media, "replaced"], cwd=root, check=True)
        first.write_bytes(original)
        subprocess.run([media, "restore"], cwd=root, check=True)
        assert saved == (root / "fixture.book").read_bytes()
        assert first.read_bytes() == original and last.read_bytes() == latest

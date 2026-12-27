"""Build an isolated portable source projection, never a second checkout.
From the repository root run python -B Tests/Architect/owners.py NEW_DIRECTORY.
Requires the named local Git objects. Only source and test files are exported.
"""
import io
from pathlib import Path
import subprocess
import sys
import zipfile

PINS = {
    "Continuum": "ca305e8e5f1656fce0706085f160aa54c80563b1",
    "Echoes": "4f4bd73a2ba30c3c34f095f979ee10e775115201",
    "Keystone": "54d58418dbbeea64bd359be54dad680cbc92ed12",
    "Quartermaster": "9fa6802055443c91cf886a10176a6ae312e79b79",
    "Fellowship": "f4698970511aa44fd638ecb49c739e584111a432",
    "Artisan": "7b43fe4efa2369ad33965452667f17040b66e101",
}
target = Path(sys.argv[1]).resolve()
target.mkdir(exist_ok=False)
total = 0
for name, ref in [("", "HEAD"), *PINS.items()]:
    paths = ["Source/UnwrittenLands/" + name]
    if name in ("Artisan", "Continuum", "Keystone"):
        paths.append("Tests/" + name)
    data = subprocess.check_output(["git", "--no-lazy-fetch", "archive", "--format=zip", ref, *paths])
    with zipfile.ZipFile(io.BytesIO(data)) as source:
        for info in source.infolist():
            relative = Path(info.filename)
            if info.is_dir() or not (relative.suffix in (".h", ".inl") or
                    relative.name in ("Willowbend.cpp", "cold_return.py")):
                continue
            if not name and relative.parts[2] in PINS:
                continue
            total += info.file_size + 4096
            if total > 64 * 1024 * 1024:
                raise ValueError("specialist overlay exceeds scratch allowance")
            dest = (target / relative).resolve()
            if not dest.is_relative_to(target):
                raise ValueError("invalid export path")
            dest.parent.mkdir(parents=True, exist_ok=True)
            with dest.open("xb") as output:
                output.write(source.read(info))
    print(name or "Architect", ref)

"""Extract only the five retained placement methods into a bounded test directory.

The C++ replay exercises the owner's actual 7b30ca9c choices with portable
vector and batch carriers. No substitute scatter or .uproject writes.
"""
from pathlib import Path
import subprocess
import sys

source = "Source/UnwrittenLands/Landscape/"
out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)


def read(name):
    return subprocess.check_output(["git", "show", "7b30ca9c:" + source + name], text=True)


stand = read("LivingLandscape.cpp")
methods = stand[stand.index("    void Colony("):stand.index("    void Mist(")]
assert methods.count("    void ") == 5
assert "Living::Beach+(S.Wood ? 0 : 3)" in methods
(out/"LivingReplay.inl").write_text(methods, encoding="utf-8")
# Headers that differ from the isolated branch. Other includes resolve via
# Source/UnwrittenLands/Landscape. Use a new empty scratch directory.
for header in ("Riffle.h", "Glade.h", "Strand.h", "Scarp.h", "Valley.h", "ArrivalGrid.h"):
    (out/header).write_text(read(header), encoding="utf-8")

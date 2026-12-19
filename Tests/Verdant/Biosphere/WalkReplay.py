"""Extract only the five retained placement methods into a bounded test directory.

The default replay uses cc929d34. Pass --pilot after the scratch directory
for the separate 91db2937 v8 trial or --passage for 9a807b3b.
No scatter or .uproject writes.
"""
from pathlib import Path
import subprocess
import sys

source = "Source/UnwrittenLands/Landscape/"
pins = {"--pilot": "91db2937", "--passage": "9a807b3b"}
if len(sys.argv) not in (2, 3) or (len(sys.argv) == 3 and sys.argv[2] not in pins):
    raise SystemExit("usage: WalkReplay.py scratch-directory [--pilot|--passage]")
revision = pins[sys.argv[2]] if len(sys.argv) == 3 else "cc929d34"
# The saved map overrides GrassCover to 2.35f. Class defaults produce
# a plausible but incorrect corridor. Requalify any replacement map.
asset = "Content/UnwrittenLands/Worlds/Maps/L_Windward.umap"
blob = subprocess.check_output(["git", "rev-parse", revision + ":" + asset], text=True).strip()
assert blob == "764cdbc7c263cb5b84d81225e2cf67fc1d11f51c"
out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)


def read(name):
    return subprocess.check_output(["git", "show", revision + ":" + source + name], text=True)


stand = read("LivingLandscape.cpp")
methods = stand[stand.index("    void Colony("):stand.index("    void Mist(")]
assert methods.count("    void ") == 5
assert "Living::Beach+(S.Wood ? 0 : 3)" in methods
(out/"LivingReplay.inl").write_text(methods, encoding="utf-8")
# Headers that differ from the isolated branch. Other includes resolve via
# Source/UnwrittenLands/Landscape. Use a new empty scratch directory.
for header in ("Riffle.h", "Glade.h", "Strand.h", "Scarp.h", "Valley.h", "ArrivalGrid.h"):
    (out/header).write_text(read(header), encoding="utf-8")

# Use Core's reach projection and runoff function in the optional ford
# precision test even on the original isolated Biosphere branch.
for header in ("Hydrology/Section.h", "CoastRunoff.h"):
    path = out/header
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(subprocess.check_output(
        ["git", "show", revision + ":Source/UnwrittenLands/" + header]))

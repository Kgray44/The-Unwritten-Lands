"""Emit float32 buried endpoints from the four signed tiers for ValeContacts."""
from pathlib import Path
import json
import struct
import sys

tools = Path(__file__).resolve().parents[3]/"Tools/Verdant/Biosphere"
sys.path.insert(0, str(tools))
import Vale
import ValeAudit

if sys.argv[2:] == ["Copse"]:
    import Copse as library
    import CopseAudit as catalogue
    budget = 12500
elif sys.argv[2:] == ["WhortleFull"]:
    import WhortleFull as library
    catalogue, budget = library, 10000
elif sys.argv[2:] == ["Lowbush"]:
    import Lowbush as library
    catalogue, budget = library, 10000
elif len(sys.argv) == 2:
    library, catalogue, budget = Vale, ValeAudit, 10000
else:
    raise SystemExit("ValeTips.py <scratch> [Copse | Lowbush | WhortleFull]")
catalog = json.loads(catalogue.RECEIPT.read_text(encoding="utf-8"))
tip = struct.Struct("<3f")
rows = []
for index, row in enumerate(catalog["forms"]):
    for tier in range(4):
        mesh = library.model(row["name"], tier)
        assert ValeAudit.inspect_mesh(mesh, budget) == row["sha256"][tier]
        for i in mesh.buried:
            xyz = tip.unpack(tip.pack(*mesh.points[i]))
            rows.append("{%d,%d,%.17g,%.17g,%.17g}," % (index, tier, *xyz))

output = Path(sys.argv[1])/(library.__name__+"Tips.inl")
output.write_text("\n".join(rows)+"\n", encoding="ascii")
print(len(rows), "terminal vertices")

if sys.argv[2:] == ["Lowbush"]:
    import FeatherMat
    samples = []
    for tier in range(4):
        m = library.Mesh(tier)
        FeatherMat.pad(m)
        for p in m.points[:m.buried[0]]:
            xyz = tip.unpack(tip.pack(*p))
            samples.append("{1,%d,%.17g,%.17g,%.17g}," % (tier, *xyz))
    (output.parent/"LowbushMat.inl").write_text("\n".join(samples)+"\n", encoding="ascii")
    print(len(samples), "upper mat samples")

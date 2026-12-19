"""Emit float32 buried endpoints from the four signed tiers for ValeContacts."""
from pathlib import Path
import json
import struct
import sys

tools = Path(__file__).resolve().parents[3]/"Tools/Verdant/Biosphere"
sys.path.insert(0, str(tools))
import Vale
import ValeAudit

catalog = json.loads(ValeAudit.RECEIPT.read_text(encoding="utf-8"))
tip = struct.Struct("<3f")
rows = []
for index, row in enumerate(catalog["forms"]):
    for tier in range(4):
        mesh = Vale.model(row["name"], tier)
        assert ValeAudit.inspect_mesh(mesh) == row["sha256"][tier]
        for i in mesh.buried:
            xyz = tip.unpack(tip.pack(*mesh.points[i]))
            rows.append("{%d,%d,%.17g,%.17g,%.17g}," % (index, tier, *xyz))

output = Path(sys.argv[1])/"ValeTips.inl"
output.write_text("\n".join(rows)+"\n", encoding="ascii")
print(len(rows), "terminal vertices")

"""Exact, private, opt-in native Alder trial receipt. No release authority."""
from pathlib import Path
import json
PINS=Path(__file__).with_name("AlderNativeTrialPins.json")
PREFIX="Content/Foundry/NativeWindStudy/"
TEXTURES="Content/BlackAlder/Textures/PivotPainter/Forest/"
def validate(raw,rows):
    pins=json.loads(PINS.read_text(encoding="utf8"))
    expected={r["package"]:r for r in pins["closure"]}
    extras=set(pins["optional_packages"])
    assert len(expected)==73 and len(extras)==13 and extras<=set(expected)
    files={r["package"]:r for r in rows}
    present={n for n in files if n.startswith(PREFIX) or n in extras}
    witness=raw.get("native_alder_trial")
    if not present and witness is None:return False
    assert present==extras
    assert witness=={k:pins[k] for k in ("report_sha256","source_files","bones","chains","triangles","slots","material_wpo")}
    for n,r in expected.items():
        assert n in files and all(files[n].get(k)==v for k,v in r.items()),n
    return True

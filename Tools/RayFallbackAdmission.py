"""Native ray-fallback geometry study admission; never a package release."""
from pathlib import Path
import json,math,re
PINS=Path(__file__).with_name("RayFallbackPins.json")
PRIOR="002a28766da8cb875a6144054f5359fd85c38e5b30142c769339f4514925e11e"
MESHES={f"Content/Megaplant_Library/Tree_{s}/Tree_{s}_01/Tree_{s}_01_{v}.uasset" for s,vs in (("Norway_Spruce","ABCD"),("European_Aspen","D")) for v in vs}
def valid_sha(s):return isinstance(s,str) and re.fullmatch("[0-9a-f]{64}",s) is not None
def verify_author_rows(rows):
    assert len(rows)==5 and {x["package"] for x in rows}==MESHES
    for r in rows:
        assert valid_sha(r["old_sha256"]) and valid_sha(r["new_sha256"]) and r["old_sha256"]!=r["new_sha256"]
        before,after=r["before"],r["after"]
        assert before["enabled"] and before["support_ray_tracing"]
        assert "RELATIVE_ERROR" in after["fallback_target"] and abs(after["fallback_relative_error"]-.25)<1.e-6
        for k in ("shape","voxel_opacity","voxel_ndf","enabled","materials","source_signature","ray_min_lod","support_ray_tracing"):
            assert before[k]==after[k],(r["package"],k)
        assert before["source_signature"]["dynamic_wind_enabled"] is True
        assert before["source_signature"]["dynamic_wind_groups"]
        assert after["lods"] and all(x["vertices"]>0 and x["sections"]>0 and len(x["materials"])==x["sections"] for x in after["lods"])
    return True
def validate(raw,rows,receipt_sha,*,pins=None):
    witness=raw.get("native_ray_fallback_trial")
    if witness is None:return False
    if pins is None:pins=json.loads(PINS.read_text(encoding="utf8"))
    assert witness==pins["witness"] and receipt_sha==pins["receipt_sha256"]
    assert witness["before_receipt_sha256"]==PRIOR and witness["fresh_verified"] is True and witness["fresh_settings_and_source_signatures"] is True
    assert witness["target_relative_error"]==.25 and valid_sha(witness["author_sha256"])
    assert verify_author_rows(pins["rows"])
    actual={r["package"]:r for r in rows}
    assert len(actual)==501
    assert all(actual[r["package"]]["sha256"]==r["new_sha256"] for r in pins["rows"])
    return True


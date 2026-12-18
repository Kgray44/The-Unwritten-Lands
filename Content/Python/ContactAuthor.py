"""Explicit one-time migration of native contact materials, no map writes."""
from pathlib import Path
import sys
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = u.SystemLibrary.get_command_line()
assert "-ContactAuthor" in args and "-unattended" in args
try:
    project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    sys.path.insert(0, str(project / "Tools"))
    import WaterContact, FootGrass, FootSoil
    jobs = (WaterContact.upgrade, FootGrass.upgrade, FootSoil.upgrade)
    if "-CreekFoamAuthor" in args:
        from hashlib import sha256
        path = project / "Content/UnwrittenLands/Environment/M_RiverOutlet.uasset"
        if "-RenderOffscreen" not in args or sha256(path.read_bytes()).hexdigest() != "239fe46e9f67db86a982868823a946d7d5e1f5cc6a9509d0bb81e3a730196312":
            raise RuntimeError("Expected the reviewed 086 river master in an isolated authoring session")
        jobs = (lambda: WaterContact.upgrade("M_RiverOutlet"),)
    for upgrade in jobs:
        if player_launched():
            raise RuntimeError("Owner began play")
        upgrade()
    u.log("GENESIS_CONTACT_AUTHOR PASS")
except Exception:
    u.log_error(traceback.format_exc())
finally:
    u.SystemLibrary.quit_editor()

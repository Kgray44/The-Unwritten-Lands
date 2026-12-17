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
    for upgrade in (WaterContact.upgrade, FootGrass.upgrade, FootSoil.upgrade):
        if player_launched():
            raise RuntimeError("Owner began play")
        upgrade()
    u.log("GENESIS_CONTACT_AUTHOR PASS")
except Exception:
    u.log_error(traceback.format_exc())
finally:
    u.SystemLibrary.quit_editor()

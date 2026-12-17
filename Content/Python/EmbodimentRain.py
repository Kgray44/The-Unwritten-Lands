"""Run the character track's regular Windward route in the integration editor."""
from pathlib import Path
import runpy
import unreal as u


def launch():
    project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    script = project / "Source/UnwrittenLands/Character/Tests/EmbodimentRain.py"
    runpy.run_path(str(script))


if "-unattended" in u.SystemLibrary.get_command_line().split():
    try:
        launch()
    except Exception:
        u.SystemLibrary.quit_editor()
        raise

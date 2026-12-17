"""Run a scoped Free Gaze regression in the integration checkout, including paths with spaces."""
from pathlib import Path
import runpy
import unreal as u

options = set(u.SystemLibrary.get_command_line().split())
assert {"-WaymarkTest", "-unattended"} <= options
routes = {"-GazeWren": "Wren", "-GazeRoute": "Route", "-GazePair": "Pair",
          "-GazeSettings": "Menu"}
chosen = [script for flag, script in routes.items() if flag in options]
if not chosen and "-GazeProbe" in options:
    chosen.append("Override")
assert len(chosen) == 1
root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
runpy.run_path(str(root / "Tests" / "FreeGaze" / (chosen[0] + ".py")), run_name="__main__")

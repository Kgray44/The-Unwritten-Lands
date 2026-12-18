"""Author the new asset only in an empty destination, then test it immediately in PIE."""
from pathlib import Path
import runpy
import traceback

import unreal as u

args = u.SystemLibrary.get_command_line().split()
assert {"-unattended","-ObservationInstrument","-AuthorFieldCamera","-FieldObservation",
        "-FieldCamera","-WaymarkTest","-FieldEvidence"} <= set(args)
try:
    root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    here = root/"Source/UnwrittenLands/Equipment/Tests"
    runpy.run_path(str(here/"FieldInstrument.py"))["author"](u)
    runpy.run_path(str(here/"FieldWalk.py"),run_name="__main__")
except Exception:
    u.log_error(traceback.format_exc())
    u.SystemLibrary.quit_editor()

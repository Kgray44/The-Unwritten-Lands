"""Author the new asset only in an empty destination, then test it immediately in PIE."""
from pathlib import Path
import runpy
import traceback

import unreal as u

args = u.SystemLibrary.get_command_line().split()
assert {"-unattended","-ObservationInstrument","-AuthorFieldCamera","-FieldObservation",
        "-FieldCamera","-WaymarkTest","-FieldEvidence"} <= set(args)
try:
    here = Path(__file__).resolve().parent
    runpy.run_path(str(here/"FieldInstrument.py"))["author"](u)
    runpy.run_path(str(here/"FieldWalk.py"))
except Exception:
    u.log_error(traceback.format_exc())
    u.SystemLibrary.quit_editor()

"""Run private wildlife imports in one leased UE editor.

Use a new minimal project with matching editor modules, shaders, the selected
pinned GLBs in Local/Fauna and the wildlife scripts. Reject the game tree.
The optional -SaveCoastal146 retains only a new unapproved stag draft here.
A zero editor exit alone does not validate any animal. Check the separate
native resource receipts and visually inspect both reductions before use.
"""
from pathlib import Path
import os
import runpy
import traceback

HERE = Path(__file__).resolve().parent


def main(ue):
    def check(condition, reason):
        if not condition:
            raise RuntimeError(reason)

    def checkpoint():
        signal = os.getenv("UNWRITTEN_REVIEW_YIELD")
        check(signal and not Path(signal).exists(), "review unavailable or player requested the machine")

    checkpoint()
    root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
    flags = set(ue.SystemLibrary.get_command_line().split())
    check({"-WildDraft", "-unattended", "-RenderOffscreen", "-SaveToUserDir"} <= flags and
          ("-SaveCoastal146" not in flags or "-AuthorCoastal146" in flags) and
          ue.SystemLibrary.get_engine_version().startswith("5.9."),
          "private editor flags")
    check(root == HERE.parents[1] and root.name.startswith("Fauna") and root.parent.name == "Tests"
          and not (root/"Source").exists() and not (root/".git").exists() and
          not (root/"Content/UnwrittenLands/Worlds").exists(), "review project required")
    editor = ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    check(world and world.get_path_name().startswith(("/Engine/Maps/Entry", "/Temp/Untitled")),
          "empty review level required")
    failures = []
    drafts = []

    def review(kind, script, entry, field, command):
        checkpoint()
        ue.log("FAUNA_IMPORT begin="+kind)
        try:
            create = runpy.run_path(str(HERE/script))[entry]
            result = create(save="-SaveCoastal146" in flags) if kind == "stag" else create()
            checkpoint()
            asset = result[0] if isinstance(result, tuple) else result
            check(not asset.get_editor_property(field), "unexpected approval")
            drafts.append(result)
            if command:
                ue.SystemLibrary.execute_console_command(world, command)
            ue.log("FAUNA_IMPORT draft="+kind+" path="+asset.get_path_name())
        except Exception:
            failures.append(kind)
            ue.log_error("FAUNA_IMPORT failure="+kind+"\n"+traceback.format_exc())

    if "-BeaverReach" in flags:
        review("beaver", "BeaverReach.py", "stage", "approved_for_brush_walk", None)
    if "-AuthorCoastal146" in flags:
        review("stag", "StagImport.py", "author", "approved_for_play", "Genesis.CheckCoastalLods Coastal146")
    if {"-OriginalStudy147", "-BrushCoat", "-BrushWalkReview"} <= flags:
        review("rabbit", "StageBrushWalk.py", "stage", "approved_for_brush_walk", "Genesis.CheckBrushDraft")
    if {"-OriginalStudy147", "-PineWindfallReview"} <= flags:
        review("squirrel", "PineCrossing.py", "retain" if "-SavePineDraft" in flags else "stage", "approved_for_brush_walk", None)
    checkpoint()
    check(drafts and not failures, "inspect per-body import failures "+str(failures))


if __name__ == "__main__":
    import unreal
    main(unreal)

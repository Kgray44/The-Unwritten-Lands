"""Core review only. Run after Arbor source authoring, once to create and once to reload."""
import os
from pathlib import Path


def inspect(ue):
    project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
    root = Path(os.environ["UNWRITTEN_REVIEW_ROOT"]).resolve() / "Tests"
    signal = Path(os.environ["UNWRITTEN_REVIEW_YIELD"])
    flags = set(ue.SystemLibrary.get_command_line().lower().split())
    write = "-authorwoodbodies" in flags
    if (project.parent != root or not (project / "ArborWindfall.uproject").is_file()
            or not {"-unattended", "-renderoffscreen", "-run=pythonscript"} <= flags
            or write == ("-checkwoodbodies" in flags) or signal.exists()):
        raise ValueError("Use a single guarded Windfall stage")
    assets = project / "Content/UnwrittenLands/Verdant"
    stems = ["SM_Blowdown_" + form for form in ("OverturnRib", "Hollow", "UndercutRib")]
    if "-woodlandrootbark" in flags:
        stems=["SM_Blowdown_UndercutBark"]
    inputs = [assets / "Arbor" / (stem + ".uasset") for stem in stems]
    outputs = [assets / "Relics" / (stem + "_Physical.uasset") for stem in stems]
    if any(p.resolve() != p or not p.is_file() for p in inputs):
        raise FileNotFoundError("Original mesh set is incomplete")
    if any(p.resolve() != p or p.exists() == write for p in outputs):
        raise ValueError("Unexpected derivative set")
    before = [p.read_bytes() for p in inputs + ([] if write else outputs)]
    world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
    if not world:
        raise RuntimeError("No private editor world")
    ue.SystemLibrary.execute_console_command(world, "Genesis.WoodBodies")
    if signal.exists() or any(not p.is_file() or not p.stat().st_size for p in outputs):
        raise RuntimeError("Incomplete collection")
    if before != [p.read_bytes() for p in inputs + ([] if write else outputs)]:
        raise RuntimeError("Source or read-only asset changed")
    ue.log("WOOD_FILES unchanged=" + str(len(before)))


if __name__ == "__main__":
    import unreal
    inspect(unreal)

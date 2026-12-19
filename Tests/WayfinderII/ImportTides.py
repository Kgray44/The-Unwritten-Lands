"""One-time Unreal editor import for the two original field interface sounds."""
import os
from pathlib import Path
import runpy
import wave
import unreal as ue

args = set(ue.SystemLibrary.get_command_line().split())
assert {"-AuthorTides", "-unattended", "-RenderOffscreen"} <= args
signal = Path(os.environ["UNWRITTEN_REVIEW_YIELD"])
root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
audio = root / "Local/WayfinderII/Audio"
source = runpy.run_path(str(root / "Tests/WayfinderII/Tide.py"))
folder = "/Game/UnwrittenLands/WayfinderII/Audio"
tools = ue.AssetToolsHelpers.get_asset_tools()
assets = ue.EditorAssetLibrary
for name in ("TideStep", "TideSelect"):
    path = audio / (name + ".wav")
    expected = source["render"](name == "TideSelect")
    with wave.open(str(path), "rb") as src:
        assert src.getparams()[:4] == (1, 2, 48000, len(expected)//2)
        assert src.readframes(src.getnframes()) == expected
    target = folder + "/" + name
    assert not signal.exists()
    if assets.does_asset_exist(target):
        ue.log_warning("Preserving existing " + target)
        continue
    assert not (root / "Content/UnwrittenLands/WayfinderII/Audio" / (name + ".uasset")).exists()
    factory = ue.SoundFactory()
    factory.set_editor_property("auto_create_cue", False)
    task = ue.AssetImportTask()
    for key, value in dict(factory=factory, filename=path.as_posix(), destination_path=folder,
                           automated=True, replace_existing=False, save=False).items():
        task.set_editor_property(key, value)
    tools.import_asset_tasks([task])
    clip, = task.get_objects()
    assert isinstance(clip, ue.SoundWave) and clip.get_path_name() == target + "." + name
    clip.set_editor_property("looping", False)
    assert assets.save_loaded_asset(clip, False)
    ue.log("WII imported " + target)

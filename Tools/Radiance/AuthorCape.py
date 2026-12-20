"""Author one private cape material in Core's isolated UE 5.9 editor.

-unattended -NoSourceControl -RenderOffscreen
-RadianceCapeOutput=/Game/UnwrittenLands/Radiance/M_CapeMotion
Keep AuthorLead.py alongside this file. Nothing runs on import.
"""
from hashlib import sha256
from importlib.util import module_from_spec, spec_from_file_location
from pathlib import Path
import os


WOOL = "/Game/UnwrittenLands/Characters/M_SaltWool"
ORIGINAL = "91d0fb8bbdc5ffb04b1442a045432db0a257d4de2e8236a0fd45cb21fdbe3605"
OUTPUT = "/Game/UnwrittenLands/Radiance/M_CapeMotion"
OBJECT = OUTPUT + ".M_CapeMotion"


def check_args(command):
    tokens = command.split()
    flags = {a.lower() for a in tokens}
    outputs = [a for a in tokens if a.lower().lstrip('"').startswith("-radiancecapeoutput")]
    if outputs != ["-RadianceCapeOutput=" + OUTPUT]:
        raise ValueError(f"expected one explicit -RadianceCapeOutput={OUTPUT}")
    if (not {"-unattended","-nosourcecontrol","-renderoffscreen"} <= flags
            or flags.intersection(("-game","-server","-nullrhi","-radiancecapevelocity"))
            or any(a.startswith("-radianceleadoutput") for a in flags)):
        raise ValueError("requires a separate unattended offscreen editor with source control off")
    if any(a.startswith("-run=") for a in flags) and "-allowcommandletrendering" not in flags:
        raise ValueError("a commandlet needs -AllowCommandletRendering")


def motion_graph(u, material):
    # UE can execute Python by file without adding the directory to sys.path.
    spec = spec_from_file_location("radiance_graph", Path(__file__).resolve().with_name("AuthorLead.py"))
    module = module_from_spec(spec)
    spec.loader.exec_module(module)
    return module.connect_motion(u, material)


def author(u):
    check_args(u.SystemLibrary.get_command_line())
    if u.SourceControl.is_enabled():
        raise RuntimeError("source control can save a duplicate prematurely")
    root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    source_file = (root / WOOL.removeprefix("/Game/")).with_suffix(".uasset")
    target = root / OUTPUT.removeprefix("/Game/")
    signal = os.getenv("UNWRITTEN_REVIEW_YIELD")
    assets, edit, props = u.EditorAssetLibrary, u.MaterialEditingLibrary, u.MaterialProperty
    wpo = props.MP_WORLD_POSITION_OFFSET
    surface = [props.MP_BASE_COLOR, props.MP_ROUGHNESS, props.MP_METALLIC, props.MP_SPECULAR]

    def guard():
        if signal and Path(signal).exists():
            raise InterruptedError("review yielded")
        if target.with_suffix(".uasset").exists() or target.with_suffix(".umap").exists():
            raise FileExistsError(OUTPUT)
        if sha256(source_file.read_bytes()).hexdigest() != ORIGINAL:
            raise ValueError("preserving edited or unrecognized wool")

    def verify(mat, path, offset):
        if (not isinstance(mat, u.Material) or mat.get_path_name() != path
                or mat.get_editor_property("blend_mode") != u.BlendMode.BLEND_OPAQUE
                or not mat.get_editor_property("two_sided")
                or edit.get_material_property_input_node(mat, wpo) != offset):
            raise RuntimeError("expected double-sided opaque wool and only the requested displacement")
        roots = [edit.get_material_property_input_node(mat, p) for p in surface]
        if any(node is None for node in roots):
            raise RuntimeError("missing dye, nap or hardware connection")
        return roots

    guard()
    if assets.does_asset_exist(OUTPUT):
        raise FileExistsError(OUTPUT)
    source = assets.load_asset(WOOL)
    before = verify(source, WOOL + ".M_SaltWool", None)
    folder, name = OUTPUT.rsplit("/", 1)
    guard()
    duplicate = u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, folder, source)
    if not duplicate or duplicate == source:
        raise RuntimeError("could not isolate the cape material")
    copied = verify(duplicate, OBJECT, None)
    if any(node in before for node in copied):
        raise RuntimeError("shared surface expression")
    duplicate.set_editor_property("max_world_position_offset_displacement", 0.)
    switch = motion_graph(u, duplicate)
    errors = edit.recompile_material(duplicate)
    if errors:
        raise RuntimeError("cape compile failed " + " | ".join(map(str, errors)))
    if (verify(duplicate, OBJECT, switch) != copied or verify(source, WOOL + ".M_SaltWool", None) != before
            or duplicate.get_editor_property("max_world_position_offset_displacement") != 0.):
        raise RuntimeError("unexpected graph change before save")
    guard()
    if not assets.save_loaded_asset(duplicate, False):
        raise RuntimeError("could not save private cape material")
    if sha256(source_file.read_bytes()).hexdigest() != ORIGINAL:
        raise RuntimeError("source changed during authoring")
    u.log("RADIANCE_CAPE_AUTHORED object=" + OBJECT)


if __name__ == "__main__":
    import unreal
    author(unreal)

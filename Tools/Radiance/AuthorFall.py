"""Core-only UE 5.9 authoring of a new, opt-in survey surface and instance."""
from hashlib import sha256
import os
from pathlib import Path

SOURCE = "/Game/UnwrittenLands/Environment/"
OUTPUT = "/Game/UnwrittenLands/Radiance/"
MASTER, INSTANCE = "M_FallSurface", "MI_FallSurface"
PINS = {
    "M_RiverSurf": "ec7d626fc5a76d668d84253fc4a2ec7cdc85b58a2f572d4f9df4c14226269ed1",
    "MI_RiverSurf": "821f25800d9f182ae8015de5f88606c2f8e76f46eeb9f4f174eb4bc1f2530274",
}
NORMAL = "SurfaceNormal = normalize(float3(-slope * WaveRelief * (1.0-0.45*foam), 1.0));"


def check_args(command):
    tokens = command.split()
    flags = {a.strip('"').lower() for a in tokens}
    dest = [a for a in tokens if a.lstrip('"').lower().startswith("-radiancefalloutput")]
    if dest != ["-RadianceFallOutput=" + OUTPUT + MASTER]:
        raise ValueError("explicit private -RadianceFallOutput required once")
    if (not {"-unattended", "-renderoffscreen", "-nosourcecontrol"} <= flags
            or flags.intersection({"-game", "-server", "-nullrhi", "-radiancefallnormal"})
            or (any(a.startswith("-run=") for a in flags) and "-allowcommandletrendering" not in flags)):
        raise ValueError("use an isolated offscreen authoring session with rendering")


def check_files(root, pending, signal):
    if signal and Path(signal).exists():
        raise InterruptedError("review yielded")
    for name, pin in PINS.items():
        source = root / SOURCE.removeprefix("/Game/") / (name + ".uasset")
        if source.stat().st_size > 256 * 1024 or sha256(source.read_bytes()).hexdigest() != pin:
            raise ValueError("unexpected river original " + name)
    for name in pending:
        target = root / OUTPUT.removeprefix("/Game/") / name
        if any(target.with_suffix(ext).exists() for ext in (".uasset", ".umap")):
            raise FileExistsError(target)


def author(u):
    check_args(u.SystemLibrary.get_command_line())
    if u.SourceControl.is_enabled():
        raise RuntimeError("disable source control during duplication")
    root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    signal = os.getenv("UNWRITTEN_REVIEW_YIELD")
    assets, edit = u.EditorAssetLibrary, u.MaterialEditingLibrary
    tools = u.AssetToolsHelpers.get_asset_tools()
    names = (MASTER, INSTANCE)
    check_files(root, names, signal)
    for name in names:
        if assets.does_asset_exist(OUTPUT + name):
            raise FileExistsError(name)

    def surface(mat, path, tangent):
        if (not isinstance(mat, u.Material) or mat.get_path_name() != path + "." + path.rsplit("/", 1)[1]
                or mat.get_editor_property("shading_model") != u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER
                or mat.get_editor_property("tangent_space_normal") != tangent):
            raise ValueError("unexpected water master " + path)
        node = edit.get_material_property_input_node(mat, u.MaterialProperty.MP_NORMAL)
        if (not isinstance(node, u.MaterialExpressionCustom)
                or node != edit.get_material_property_input_node(mat, u.MaterialProperty.MP_BASE_COLOR)
                or node.get_editor_property("code").count(NORMAL) != 1):
            raise ValueError("unrecognized surface graph")
        return node

    def verify(mi, path, parent):
        if (not isinstance(mi, u.MaterialInstanceConstant)
                or mi.get_path_name() != path + "." + path.rsplit("/", 1)[1]
                or mi.get_editor_property("parent") != parent):
            raise ValueError("unexpected water instance " + path)

    master, instance = (assets.load_asset(SOURCE + name) for name in PINS)
    before = surface(master, SOURCE + "M_RiverSurf", False)
    verify(instance, SOURCE + "MI_RiverSurf", master)
    check_files(root, names, signal)
    trial = tools.duplicate_asset(MASTER, OUTPUT.rstrip("/"), master)
    copied = surface(trial, OUTPUT + MASTER, False)
    code = before.get_editor_property("code")
    if copied == before or copied.get_editor_property("code") != code:
        raise RuntimeError("expected an independent copy of the existing graph")
    trial.set_editor_property("tangent_space_normal", True)
    errors = edit.recompile_material(trial)
    if errors:
        raise RuntimeError("water compile failed " + " | ".join(map(str, errors)))
    check_files(root, names, signal)
    mi = tools.duplicate_asset(INSTANCE, OUTPUT.rstrip("/"), instance)
    verify(mi, OUTPUT + INSTANCE, master)
    edit.set_material_instance_parent(mi, trial)
    edit.update_material_instance(mi)
    verify(mi, OUTPUT + INSTANCE, trial)
    verify(instance, SOURCE + "MI_RiverSurf", master)
    for mat, path, tangent in ((trial, OUTPUT + MASTER, True), (master, SOURCE + "M_RiverSurf", False)):
        if surface(mat, path, tangent).get_editor_property("code") != code:
            raise RuntimeError("unexpected change to surface code")
    for i, obj in enumerate((trial, mi)):
        check_files(root, names[i:], signal)
        if not assets.save_loaded_asset(obj, False):
            raise RuntimeError("could not save " + names[i])
    check_files(root, (), signal)
    u.log("RADIANCE_FALL_AUTHORED stockTangent=0 trialTangent=1 object=" + mi.get_path_name())


if __name__ == "__main__":
    import unreal
    author(unreal)

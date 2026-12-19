"""Core-only UE 5.9 editor authoring of the seated lead velocity trial.

Use -unattended -NoSourceControl with a renderer and the explicit new
-RadianceLeadOutput=/Game/UnwrittenLands/Radiance/M_LeadMotion package.
Importing this module never loads Unreal or creates an asset.
"""
from pathlib import Path


FINISH = "/Game/UnwrittenLands/Equipment/M_FieldFinish"
OUTPUT = "/Game/UnwrittenLands/Radiance/M_LeadMotion"
OBJECT = OUTPUT + ".M_LeadMotion"


def check_args(command):
    args = command.split()
    flags = {a.lower() for a in args}
    outputs = [a for a in args if a.lower().startswith("-radianceleadoutput")]
    if outputs != ["-RadianceLeadOutput=" + OUTPUT]:
        raise ValueError(f"expected one explicit -RadianceLeadOutput={OUTPUT}")
    if "-unattended" not in flags or flags.intersection(("-game", "-server", "-nullrhi")):
        raise ValueError("requires an isolated unattended editor with rendering")
    if any(a.startswith("-run=") for a in flags) and "-allowcommandletrendering" not in flags:
        raise ValueError("a commandlet needs -AllowCommandletRendering")


def connect_motion(u, material):
    edit = u.MaterialEditingLibrary
    wpo = u.MaterialProperty.MP_WORLD_POSITION_OFFSET

    def node(kind, x, y, **fields):
        expr = edit.create_material_expression(material, kind, x, y)
        if not expr:
            raise RuntimeError(f"cannot add {kind}")
        for k, v in fields.items():
            expr.set_editor_property(k, v)
        return expr

    def wire(src, dest, pin):
        if not edit.connect_material_expressions(src, "", dest, pin):
            raise RuntimeError(f"failed to connect {pin}")

    # UV1.xy, UV2.x are the world-space correction for the previous
    # position only. Keep the current silhouette, shading and bounds.
    xy = node(u.MaterialExpressionTextureCoordinate, -960, 720, coordinate_index=1)
    z = node(u.MaterialExpressionTextureCoordinate, -960, 960, coordinate_index=2)
    red = node(u.MaterialExpressionComponentMask, -730, 960, r=True, g=False, b=False, a=False)
    vector = node(u.MaterialExpressionAppendVector, -490, 750)
    zero = node(u.MaterialExpressionConstant3Vector, -490, 460, constant=u.LinearColor(0., 0., 0., 1.))
    switch = node(u.MaterialExpressionPreviousFrameSwitch, -240, 620)
    wire(z, red, "Input")
    wire(xy, vector, "A")
    wire(red, vector, "B")
    wire(zero, switch, "Current Frame")
    wire(vector, switch, "Previous Frame")
    if not edit.connect_material_property(switch, "", wpo):
        raise RuntimeError("could not bind previous shape to WPO")
    for dest, sources in ((red, [z]), (vector, [xy, red]), (switch, [zero, vector])):
        if list(edit.get_inputs_for_material_expression(material, dest)) != sources:
            raise RuntimeError("incorrect lead motion input order")
    if edit.get_material_property_input_node(material, wpo) != switch:
        raise RuntimeError("unbound lead motion")
    return switch


def author(u):
    check_args(u.SystemLibrary.get_command_line())
    # UE's DuplicateAsset may save immediately when source control is on.
    if u.SourceControl.is_enabled():
        raise RuntimeError("disable source control for this isolated authoring process")
    assets, edit = u.EditorAssetLibrary, u.MaterialEditingLibrary
    root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    target = root / OUTPUT.removeprefix("/Game/")
    if (assets.does_asset_exist(OUTPUT) or target.with_suffix(".uasset").exists()
            or target.with_suffix(".umap").exists()):
        raise FileExistsError(OUTPUT)
    source = assets.load_asset(FINISH)
    wpo = u.MaterialProperty.MP_WORLD_POSITION_OFFSET
    if (not isinstance(source, u.Material) or source.get_path_name() != FINISH + ".M_FieldFinish"
            or source.get_editor_property("blend_mode") != u.BlendMode.BLEND_OPAQUE
            or edit.get_material_property_input_node(source, wpo) is not None):
        raise RuntimeError("expected the original opaque field finish without WPO")

    folder, name = OUTPUT.rsplit("/", 1)
    mat = u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, folder, source)
    if not mat or mat == source or mat.get_path_name() != OBJECT:
        raise RuntimeError("could not isolate a new lead material")
    # Override only on the duplicate. A positive clamp truncates fast motion.
    mat.set_editor_property("max_world_position_offset_displacement", 0.)
    switch = connect_motion(u, mat)
    errors = edit.recompile_material(mat)
    if errors:
        raise RuntimeError("lead compile failed " + " | ".join(map(str, errors)))
    if (edit.get_material_property_input_node(mat, wpo) != switch
            or edit.get_material_property_input_node(source, wpo) is not None
            or target.with_suffix(".uasset").exists()):
        raise RuntimeError("unexpected graph or output change before save")
    if not assets.save_loaded_asset(mat, False):
        raise RuntimeError("could not save lead material")
    u.log("RADIANCE_LEAD_AUTHORED object=" + OBJECT)


if __name__ == "__main__":
    import unreal
    author(unreal)

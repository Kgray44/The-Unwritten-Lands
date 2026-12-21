"""Development editor only. Preserve the three original material expressions."""
from hashlib import sha256
from pathlib import Path
import os

FOLDER = "/Game/UnwrittenLands/Verdant/Bough"
ORIGINAL = FOLDER + "/M_SunleafMaple"
NAME = "M_OrdinalMaple"
SOURCE = "d74221960ee7879046411a55d68f8b6d450cd1e47da53cc941b1bb2edf11ce2e"


def author(u):
    args = set(u.SystemLibrary.get_command_line().split())
    signal = os.getenv("UNWRITTEN_REVIEW_YIELD")
    if not signal or not {"-RenderOffscreen","-unattended","-OrdinalMapleAuthor"} <= args:
        raise RuntimeError("Expected isolated editor with Core lease")
    assets, edit = u.EditorAssetLibrary, u.MaterialEditingLibrary
    content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    dst = FOLDER + "/" + NAME

    def check():
        if Path(signal).exists():
            raise InterruptedError("Yield")
        if sha256((content/(ORIGINAL[6:]+".uasset")).read_bytes()).hexdigest() != SOURCE:
            raise ValueError(ORIGINAL)
        if (content/(dst[6:]+".uasset")).exists() or assets.does_asset_exist(dst):
            raise FileExistsError(dst)

    def roots(mat):
        p = u.MaterialProperty
        return tuple(edit.get_material_property_input_node(mat, output) for output in
                     (p.MP_WORLD_POSITION_OFFSET, p.MP_OPACITY_MASK, p.MP_BASE_COLOR))

    def bodies(nodes):
        return tuple(n.get_editor_property("code") for n in nodes)

    check()
    base = assets.load_asset(ORIGINAL)
    old = roots(base)
    text = bodies(old)
    check()
    mat = u.AssetToolsHelpers.get_asset_tools().duplicate_asset(NAME, FOLDER, base)
    if not isinstance(mat, u.Material) or mat.get_path_name() != dst+"."+NAME:
        raise ValueError(dst)
    outputs = roots(mat)
    if any(n in old for n in outputs) or bodies(outputs) != text:
        raise ValueError("Source and duplicate must be independent")
    phase = edit.create_material_expression(mat, u.MaterialExpressionPerInstanceCustomData, -2550, 1230)
    phase.set_editor_property("data_index", 0)
    phase.set_editor_property("const_default_value", 0.)
    interp = edit.create_material_expression(mat, u.MaterialExpressionVertexInterpolator, -2220, 1240)
    wind, mask, colour = outputs
    for a,b,pin in ((phase,wind,"Randomness"), (phase,interp,"VS"),
                    (interp,mask,"Randomness"), (interp,colour,"Randomness")):
        if not edit.connect_material_expressions(a,"",b,pin):
            raise ValueError(pin)
    errors = edit.recompile_material(mat)
    if errors or bodies(roots(base)) != text or bodies(roots(mat)) != text:
        raise ValueError(f"Maple compile or expression mismatch {errors}")
    if Path(signal).exists():
        raise InterruptedError("Yield")
    if not assets.save_loaded_asset(mat,False):
        raise RuntimeError(dst)
    u.log(f"ORDINAL_MAPLE saved={dst} slot=0 inputs=3 source={SOURCE}")


if __name__ == "__main__":
    import unreal
    author(unreal)

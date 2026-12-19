"""Opt-in high wind for the compact and pocket nursery cohort.

Duplicate the exact approved graph. Only the tall stem wind term changes.
No writes on import, no runtime selection and no in-place asset upgrade.
"""
from hashlib import sha256
import os
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Underbrush as stock

NAME = "M_UnderbrushSway"
SOURCE = "b9dd9fc13a181a7f595c333f6d89a845ede4fa10d2862d8909ec84d6f52b4aaf"
DRIVER = "462ae0c516815fdfb405eb49e4b729a33e9b2867d7a04ffc13987b5a357b4a8e"

# Increasing steady downwind force alone would push a stiff leader into
# its .15 limit. Let the existing faster wave bend it across the wind
# while the slower bank rolls it forward and back. Stay on the original
# phase as wind rises or falls. Use local authored height, never Z scale.
SWAY = """    [branch] if (stem && BrushShape.z > 150. && speed > 7.)
    {
        float squall = smoothstep(7.,13.,speed);
        float gustLift = saturate(Wind.z)*front;
        float across = (1.18+.40*gustLift)*wave-.41*sway;
        float along = .46*sway-.32*wave;
        lean += squall*(side*across+dir*along);
    }
"""


def derive(code):
    marker = "    float drive = speed/"
    if sha256(code.encode()).hexdigest() != DRIVER or code.count(marker) != 1:
        raise ValueError("Review changed underbrush motion")
    return code.replace(marker, SWAY+marker)


MOTION = derive(stock.MOTION)


def create(u):
    flags = set(u.SystemLibrary.get_command_line().split())
    signal = os.environ.get("UNWRITTEN_REVIEW_YIELD")
    if not {"-UnderbrushSwayAuthor", "-unattended", "-RenderOffscreen"} <= flags or not signal:
        raise RuntimeError("Require an admitted private sway author job")
    if flags.intersection({"-UnderbrushAuthor", "-HerbWindAuthor", "-LandscapeAuthor", "-NullRHI", "-game"}):
        raise RuntimeError("Only one private author operation")
    assets, edit = u.EditorAssetLibrary, u.MaterialEditingLibrary
    content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    parent = stock.base.ROOT+"/"+stock.NAME
    path = stock.base.ROOT+"/"+NAME

    def file(asset):
        return content/(asset.removeprefix("/Game/")+".uasset")

    def preserve():
        for asset, digest in ((parent, SOURCE), (stock.FIELD, stock.FIELD_HASH)):
            if sha256(file(asset).read_bytes()).hexdigest() != digest:
                raise ValueError("Preserve edited "+asset)

    def guard():
        if Path(signal).exists():
            raise InterruptedError("Yield before authoring")
        if assets.does_asset_exist(path) or file(path).exists():
            raise FileExistsError(path)

    def node(mat, expected):
        pin = edit.get_material_property_input_node(mat, u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
        if not isinstance(pin, u.MaterialExpressionCustom) or pin.get_editor_property("code").replace("\r", "") != expected:
            raise ValueError("Review edited WPO")
        if mat.get_editor_property("max_world_position_offset_displacement") != stock.base.LIMIT_CM:
            raise ValueError("Review changed WPO bounds")
        names = [str(name) for name in edit.get_material_expression_input_names(pin)]
        stock.FootGrass.check_pins(names, True)
        return pin, names

    guard()
    preserve()
    src = assets.load_asset(parent)
    if not isinstance(src, u.Material) or src.get_path_name() != parent+"."+stock.NAME:
        raise RuntimeError("Missing original underbrush")
    original, pins = node(src, stock.MOTION)
    guard()
    mat = u.AssetToolsHelpers.get_asset_tools().duplicate_asset(NAME, stock.base.ROOT, src)
    if not isinstance(mat, u.Material) or mat == src or mat.get_path_name() != path+"."+NAME:
        raise RuntimeError("Unexpected asset")
    target, copied = node(mat, stock.MOTION)
    if target == original or copied != pins:
        raise RuntimeError("Expected independent graph with identical pins")
    target.set_editor_property("code", MOTION)
    errors = edit.recompile_material(mat)
    if errors or node(mat, MOTION)[1] != pins or node(src, stock.MOTION)[1] != pins:
        raise RuntimeError(f"Verify sway graph {errors}")
    if not assets.save_loaded_asset(mat, False):
        raise RuntimeError("Unable to save "+path)
    preserve()
    u.log(f"SWAY native={path} pins={len(stock.base.CONTACT_PINS)} bound_cm={stock.base.LIMIT_CM}")
    return mat


if __name__ == "__main__":
    import unreal
    create(unreal)

"""One-time UE migration of the original, versioned Wren material.

Only the original game-authored package may be upgraded. Preserve every
material wire, default parameter and asset reference. No map saves.
"""
from hashlib import sha256
from pathlib import Path
import sys
import traceback

sys.path.insert(0,str(Path(__file__).resolve().parent))
from EmbodimentPortrait import ROOT,CHESTNUT,CROWN
from EmbodimentShaderCheck import assemble


def upgrade(u):
    args = set(u.SystemLibrary.get_command_line().split())
    if not {"-unattended","-AuthorWanderer","-RadialCrown"}<=args:
        raise ValueError("Expected isolated native authoring route")
    filename = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    filename /= ROOT.removeprefix("/Game/") + "/" + CHESTNUT + ".uasset"
    def original():
        if sha256(filename.read_bytes()).hexdigest()!="6d787a5663495d27b6c4520293a379e3f859d823c03115fa665480c4088ab671":
            raise ValueError("Preserving changed or already upgraded Chestnut asset")
    original()
    mat = u.EditorAssetLibrary.load_asset(ROOT+"/"+CHESTNUT)
    lib = u.MaterialEditingLibrary
    slot = u.MaterialProperty.MP_WORLD_POSITION_OFFSET
    node = lib.get_material_property_input_node(mat,slot)
    expected = assemble(CHESTNUT)["MP_WORLD_POSITION_OFFSET"].code
    if (not isinstance(node,u.MaterialExpressionCustom) or expected.count(CROWN)!=1 or
            node.get_editor_property("code").replace("\r\n","\n")!=expected.replace(CROWN,"")):
        raise RuntimeError("Preserving unexpected Wren graph")
    node.set_editor_property("code",expected)
    lib.recompile_material(mat)
    if lib.get_material_property_input_node(mat,slot).get_editor_property("code")!=expected:
        raise RuntimeError("Vertex expression did not bind")
    original()
    if not u.EditorAssetLibrary.save_loaded_asset(mat,False):
        raise RuntimeError("Material save failed")
    u.log("EMBODY_PORTRAIT PASS radial crown "+sha256(filename.read_bytes()).hexdigest())


if __name__=="__main__":
    import unreal
    try:
        upgrade(unreal)
    except Exception:
        unreal.log_error(traceback.format_exc())
        unreal.log("EMBODY_PORTRAIT FAIL")
    finally:
        unreal.SystemLibrary.quit_editor()

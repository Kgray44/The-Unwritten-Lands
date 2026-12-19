"""Create three independent wind masters in an isolated UE 5.9 author project."""
import os
from pathlib import Path
import sys
from hashlib import sha256

here = Path(__file__).resolve().parent
sys.path[:0] = [str(here.parent), str(here/"Arbor")]
import Tissue
import MapleTissue
import BirchTissue

ROOT = "/Game/UnwrittenLands/Verdant"
INPUTS = {
    "M_RedSpruceCove": "5354400057995e7eb5326043d505d52ae80721861748636e362ece4a0a2021c4",
    "M_PaperBirch": "c9455ba5486c8321c47e5314d77d645b9bd896bb2c92b2b644597f360f04d4ae",
    "M_SugarMaple": "e111aa44d775326c850a793beeec2977d11d4d1dd98db9c3d07d8979d9ab0666",
    "T_RedSpruce_Shoots": "06db9529884da9dbd6ec58f76c107ea15de7a2be3ad37e4a397b14b1cf22dfcd",
}
# The slow leader and its faster boughs share the existing spatial gust,
# instance phase and clock. A flexible branch trails the central stem.
# The original shaft lock, height, mesh-space clamp and eye fade still apply.
PROFILE = (
    ("M_RedSpruceCove", "M_BoughSpruce", Tissue.SWAY, "slow*.75", "bend", "tremor", 1.39),
    ("M_SugarMaple", "M_BoughMaple", MapleTissue.SWAY, "sin(1.16*t+phase)", "bough-.62*Flex", "flutter", 1.16),
    ("M_PaperBirch", "M_BoughBirch", BirchTissue.SWAY, "sin(1.63*t+phase)", "bend-.86*Flex", "flutter", 1.63),
)


def motion(row):
    _, _, old, leader, twig, leaf, rate = row
    assert old.endswith(Tissue.LIMIT)
    return old[:-len(Tissue.LIMIT)]+f"""
// Only the crown follows the low frequency roll. The small side shoots
// move with their existing flex weights. Response and far fade still
// suppress all movement even when the branch parameter is nonzero.
float roll = {leader};
float recoil = sin({rate}*t+phase-1.24-.58*h);
float strong = smoothstep(11.8,16.,speed);
float pressure = saturate(BoughSway)*drive*farFade*(.70+.30*strong);
float loadBank = .62+.61*gust;
float upper = h*h;
float follow = ({twig});
float2 stemPush = dir*(7.4*roll+3.7*eddy+1.8*wfBank)
                + side*(7.3*recoil+3.6*eddy);
float2 tipPush = dir*(3.5*follow+1.9*ripple)
               + side*(4.5*follow+2.4*recoil+1.3*({leaf}));
motion.xy += pressure*loadBank*(upper*stemPush+Flex*tipPush);
motion.z += pressure*loadBank*Flex*(1.15*follow+.62*({leaf}));
"""+Tissue.LIMIT


def author(u):
    signal = os.getenv("UNWRITTEN_REVIEW_YIELD")
    if not signal or not {"-BoughAuthor", "-unattended", "-RenderOffscreen"} <= set(u.SystemLibrary.get_command_line().split()):
        raise RuntimeError("Use a dedicated BoughAuthor window")
    content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    assets, edit = u.EditorAssetLibrary, u.MaterialEditingLibrary

    def verify():
        if Path(signal).exists():
            raise InterruptedError("Window yielded")
        for name, digest in INPUTS.items():
            src = content/"UnwrittenLands/Verdant/Arbor"/(name+".uasset")
            if sha256(src.read_bytes()).hexdigest()!=digest:
                raise RuntimeError(name)

    def fresh(name):
        if (content/"UnwrittenLands/Verdant/Bough"/(name+".uasset")).exists() or assets.does_asset_exist(ROOT+"/Bough/"+name):
            raise FileExistsError(name)

    verify()
    for row in PROFILE:
        fresh(row[1])
    prop = u.MaterialProperty.MP_WORLD_POSITION_OFFSET
    for row in PROFILE:
        base, name, old = row[:3]
        verify()
        src = assets.load_asset(ROOT+"/Arbor/"+base)
        oldnode = edit.get_material_property_input_node(src, prop)
        if oldnode.get_editor_property("code").replace("\r","")!=old:
            raise ValueError("Unexpected source graph "+base)
        fresh(name)
        out = u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, ROOT+"/Bough", src)
        if not isinstance(out,u.Material) or out.get_path_name()!=ROOT+"/Bough/"+name+"."+name:
            raise RuntimeError(name)
        node = edit.get_material_property_input_node(out,prop)
        if not node or node==oldnode:
            raise ValueError("Expected independent expression")
        strength = edit.create_material_expression(out,u.MaterialExpressionScalarParameter,-2380,1910)
        strength.set_editor_property("parameter_name","BoughSway")
        strength.set_editor_property("default_value",1.)
        strength.set_editor_property("group","Wind")
        edit.add_custom_input(node,"BoughSway")
        if not edit.connect_material_expressions(strength,"",node,"BoughSway"):
            raise ValueError(name)
        code = motion(row)
        node.set_editor_property("code",code)
        errors = edit.recompile_material(out)
        if errors or node.get_editor_property("code").replace("\r","")!=code:
            raise ValueError(str(errors))
        verify()
        if not assets.save_loaded_asset(out,False):
            raise RuntimeError("Save "+name)
        u.log(f"BOUGH_AUTHORED {name} motion={sha256(code.encode()).hexdigest()}")
    verify()
    u.log("BOUGH_COMPLETE count=3")


if __name__=="__main__":
    import unreal
    author(unreal)

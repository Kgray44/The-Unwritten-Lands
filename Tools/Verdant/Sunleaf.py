"""Author additive foliage masters from the three verified wind materials."""
import os
from hashlib import sha256
from pathlib import Path

ROOT = "/Game/UnwrittenLands/Verdant/Bough"
SOURCES = {
    "Spruce": ("0828d4d90d4239685c0e9d80c4d6f102784208e20db53e12e0c0a8a0012a8c98", "result", "trans", ".17"),
    "Maple": ("23f71894661109a14126319a7995c8b180d3d5ad1d58e930f332e19faed83e99", "color", "scatter", ".14"),
    "Birch": ("aa300ff8524373747e26463e60d6a303a87f2a9c1fa01f43ff714aee7984766a", "result", "trans", ".12"),
}


def surface(species, code):
    _, rgb, scatter, gain = SOURCES[species]
    line = "Glow = "+rgb+"*"+scatter+"*"
    if code.count(line)!=1 or "LeafChroma" in code:
        raise ValueError(species)
    # The tissue shader already excludes wood from transmission, including
    # the packed spruce branch mask. Increase chroma around linear luminance.
    return code.replace(line, f"""
float tissue = saturate(LeafChroma)*saturate(5.*{scatter})*(1.-.65*saturate(Wetness));
float leafY = dot({rgb}, float3(.2126,.7152,.0722));
{rgb} = saturate({rgb}+({rgb}-leafY)*({gain}*tissue));
Glow = {rgb}*{scatter}*(1.+float3(.084,.037,-.018)*tissue)*""")


def author(u):
    signal = os.environ["UNWRITTEN_REVIEW_YIELD"]
    if not {"-SunleafAuthor","-unattended","-RenderOffscreen"} <= set(u.SystemLibrary.get_command_line().split()):
        raise RuntimeError("Requires private authoring project")
    folder = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))/ROOT[6:]
    assets, edit = u.EditorAssetLibrary, u.MaterialEditingLibrary
    prop = u.MaterialProperty.MP_BASE_COLOR
    wpo = u.MaterialProperty.MP_WORLD_POSITION_OFFSET

    def verify():
        if Path(signal).exists():
            raise InterruptedError("Yielded")
        for kind, row in SOURCES.items():
            if sha256((folder/f"M_Bough{kind}.uasset").read_bytes()).hexdigest()!=row[0]:
                raise ValueError(kind)

    def code(material, slot):
        return edit.get_material_property_input_node(material, slot).get_editor_property("code").replace("\r","")

    verify()
    for kind in SOURCES:
        name = "M_Sunleaf"+kind
        if (folder/(name+".uasset")).exists() or assets.does_asset_exist(ROOT+"/"+name):
            raise FileExistsError(name)
    for kind in SOURCES:
        verify()
        name = "M_Sunleaf"+kind
        src = assets.load_asset(ROOT+"/M_Bough"+kind)
        original = code(src,prop)
        new = surface(kind,original)
        out = u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, ROOT, src)
        if not isinstance(out,u.Material) or out.get_path_name()!=ROOT+"/"+name+"."+name:
            raise RuntimeError(name)
        node = edit.get_material_property_input_node(out, prop)
        if node==edit.get_material_property_input_node(src,prop):
            raise RuntimeError("Shared graph")
        param = edit.create_material_expression(out,u.MaterialExpressionScalarParameter,-2340,490)
        param.set_editor_property("parameter_name","LeafChroma")
        param.set_editor_property("default_value",1.)
        param.set_editor_property("group","Foliage")
        edit.add_custom_input(node,"LeafChroma")
        if not edit.connect_material_expressions(param,"",node,"LeafChroma"):
            raise RuntimeError(name)
        node.set_editor_property("code",new)
        errors = edit.recompile_material(out)
        if errors or code(src,prop)!=original or code(out,prop)!=new or code(out,wpo)!=code(src,wpo):
            raise ValueError(str(errors))
        verify()
        if not assets.save_loaded_asset(out,False):
            raise RuntimeError(name)
        u.log(f"SUNLEAF_SAVED {name} surface={sha256(new.encode()).hexdigest()}")
    verify()
    u.log("SUNLEAF_COMPLETE count=3")


if __name__=="__main__":
    import unreal
    author(unreal)

"""UE 5.9, private F1 authoring project only. Never load the playable map."""
from hashlib import sha256
import json
import os
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0, str(Path(__file__).resolve().parent))
from Surfaces import BAR_PARAMS, CHANNELS, ORIGINALS, PARAMS, derive, with_shingle

PROJECT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
STAGE = Path(__file__).resolve().parents[3] / "Tests/Verdant/Aesthetica/Generated"
OUTPUT = "/Game/UnwrittenLands/Verdant/Aesthetica/"
SOURCE = "/Game/UnwrittenLands/Environment/"
MEL = ue.MaterialEditingLibrary
ASSETS = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
PROP = ue.MaterialProperty
SIGNAL = Path(os.environ["UNWRITTEN_REVIEW_YIELD"])
PROFILES = {
    "Base": (ue.TextureCompressionSettings.TC_DEFAULT, ue.MaterialSamplerType.SAMPLERTYPE_COLOR),
    "Normal": (ue.TextureCompressionSettings.TC_NORMALMAP, ue.MaterialSamplerType.SAMPLERTYPE_NORMAL),
    "ORH": (ue.TextureCompressionSettings.TC_BC7, ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
    "Field": (ue.TextureCompressionSettings.TC_BC7, ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
}


def require(value, label):
    if not value:
        raise RuntimeError(label)
    return value


def available(folder, name):
    require(not SIGNAL.exists(), "Yield to player")
    require(not ASSETS.does_asset_exist(folder+"/"+name), "Preserve " + name)


def texture(kind, channel, edition, size=1024):
    folder = OUTPUT + edition
    name = "T_" + kind + "_" + channel
    available(folder, name)
    path = PROJECT / "Tests/Verdant/Aesthetica/Generated" / edition / (name+".tga")
    task = ue.AssetImportTask()
    # Explicit TGA factory keeps source metadata package-relative. The default
    # Interchange factory also serializes its absolute workstation node UID.
    for key, value in dict(filename=path.as_posix(), destination_path=folder, factory=ue.TextureFactory(),
                           replace_existing=False, automated=True, save=False).items():
        task.set_editor_property(key, value)
    TOOLS.import_asset_tasks([task])
    tex, = task.get_objects()
    require(isinstance(tex, ue.Texture2D) and tex.get_path_name() == folder+"/"+name+"."+name, name)
    params = {"compression_settings": PROFILES[channel][0], "srgb": channel == "Base",
              "never_stream": False, "virtual_texture_streaming": False, "flip_green_channel": False,
              "address_x": ue.TextureAddress.TA_WRAP, "address_y": ue.TextureAddress.TA_WRAP}
    for key, value in params.items():
        if tex.get_editor_property(key) != value:
            tex.set_editor_property(key, value)
    # UE 5.9 GetSizeX/Y can return the proxy size while BC7 work is pending.
    # UTexture2D::PreSave finishes that asset's compilation before serialization.
    require(ASSETS.save_loaded_asset(tex, False), "Save " + name)
    dimensions = tex.blueprint_get_size_x(), tex.blueprint_get_size_y()
    require(dimensions == (size, size), f"{name} saved dimensions {dimensions}")
    for key, value in params.items():
        require(tex.get_editor_property(key) == value, name + " " + key)
    ue.log("VA_TEXTURE %s %s %s" % (name, dimensions, params))
    return tex


def graph(material):
    node = MEL.get_material_property_input_node(material, PROP.MP_BASE_COLOR)
    require(isinstance(node, ue.MaterialExpressionCustom), "Check custom shader")
    for target in (PROP.MP_NORMAL, PROP.MP_ROUGHNESS):
        require(MEL.get_material_property_input_node(material, target) == node, "Unexpected wiring")
    require(not MEL.get_material_property_input_node(material, PROP.MP_AMBIENT_OCCLUSION), "AO in use")
    return node


def report(material):
    stats = MEL.get_statistics(material)
    keys = ("num_vertex_shader_instructions", "num_pixel_shader_instructions",
            "num_samplers", "num_pixel_texture_samples")
    ue.log("VA_STATS %s %s" % (material.get_name(), {k: stats.get_editor_property(k) for k in keys}))


def surface(kind, src, parent, code, primary=None):
    edition = "F2" if primary else "F1"
    folder = OUTPUT + edition
    maps = {channel: texture(kind, channel, edition) for channel in CHANNELS}
    name = "M_" + kind
    available(folder, name)
    material = TOOLS.duplicate_asset(name, folder, src)
    require(material and material != src, "Duplicate " + name)
    node = graph(material)
    require(node != graph(src), "Shared node")

    def pin(key, cls, **kw):
        param = MEL.create_material_expression(material, cls)
        for k, value in dict(parameter_name=key, group="Verdant surface", **kw).items():
            param.set_editor_property(k, value)
        MEL.add_custom_input(node, key)
        require(MEL.connect_material_expressions(param, "", node, key), "Pin " + key)

    sets = (("Va", primary), ("Vb", maps)) if primary else (("Va", maps),)
    for prefix, textures in sets:
        for channel, tex in textures.items():
            pin(prefix+channel+"Map", ue.MaterialExpressionTextureObjectParameter,
                texture=tex, sampler_type=PROFILES[channel][1])
    for key, value in (PARAMS | (BAR_PARAMS if primary else {})).items():
        pin(key, ue.MaterialExpressionScalarParameter, default_value=value)
    MEL.add_custom_output(node, "SurfaceAO", ue.CustomMaterialOutputType.CMOT_FLOAT1)
    node.set_editor_property("code", code)
    require(MEL.connect_material_property(node, "SurfaceAO", PROP.MP_AMBIENT_OCCLUSION), "AO output")
    MEL.layout_material_expressions(material)
    errors = MEL.recompile_material(material)
    require(not errors, "Shader " + name + " " + str(errors))
    require(ASSETS.save_loaded_asset(material, False), "Save " + name)
    report(src)
    report(material)
    name = "MI_" + kind
    available(folder, name)
    instance = TOOLS.duplicate_asset(name, folder, parent)
    require(instance and instance != parent, "Duplicate " + name)
    MEL.set_material_instance_parent(instance, material)
    MEL.update_material_instance(instance)
    require(instance.get_editor_property("parent") == material, "Parent " + name)
    require(ASSETS.save_loaded_asset(instance, False), "Save " + name)
    ue.log("VA_GRAPH %s %s" % (name, sha256(code.encode()).hexdigest()))
    return maps


def main():
    require(PROJECT.parent == STAGE and (PROJECT/"VASurfaces.uproject").is_file(), "Private project only")
    require({"-AuthorVerdantV4", "-unattended", "-RenderOffscreen"} <=
            set(ue.SystemLibrary.get_command_line().split()), "Use approved lease launch")
    jobs = {}
    for kind, (base, _) in ORIGINALS.items():
        src = ASSETS.load_asset(SOURCE+"M_"+base)
        parent = ASSETS.load_asset(SOURCE+"MI_"+base)
        require(src and parent and parent.get_editor_property("parent") == src, base)
        jobs[kind] = (src, parent, derive(kind, graph(src).get_editor_property("code")))
    bars = "-AuthorBars" in ue.SystemLibrary.get_command_line().split()
    if bars:
        src, parent, floor = jobs["Duff"]
        jobs["Shingle"] = (src, parent, with_shingle(floor))
    for kind in jobs:
        edition = "F2" if kind == "Shingle" else "F1"
        files = json.loads((Path(__file__).parent / (edition+".json")).read_text())["files"]
        for prefix in ("M_", "MI_"):
            available(OUTPUT+edition, prefix + kind)
        for channel in CHANNELS:
            name = "T_"+kind+"_"+channel
            available(OUTPUT+edition, name)
            data = PROJECT / "Tests/Verdant/Aesthetica/Generated" / edition / (name+".tga")
            require(sha256(data.read_bytes()).hexdigest() == files[data.name]["sha256"], "Digest " + name)
    surface("Gneiss", *jobs["Gneiss"])
    duff = surface("Duff", *jobs["Duff"])
    ue.log("VA_F1_AUTHORED")
    if bars:
        surface("Shingle", *jobs["Shingle"], primary=duff)
        ue.log("VA_F2_AUTHORED")
    # One native format and mip snapshot in the private authoring editor.
    # No gameplay or timing capture, no texture pinning or residency requests.
    if not SIGNAL.exists():
        world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
        ue.SystemLibrary.execute_console_command(world, "ListTextures -CSV")


if __name__ == "__main__":
    main()

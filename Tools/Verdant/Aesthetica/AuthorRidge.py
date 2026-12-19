"""Isolated UE authoring. Two independent opt-in instances on the F1 texture set."""
from hashlib import sha256
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Ridge
from Author import (ASSETS, MEL, PROFILES, PROJECT, PROP, STAGE, TOOLS,
                    available, report, require)
from Surfaces import CHANNELS

FOLDER = Ridge.ROOT + "F3"
F1 = Ridge.ROOT + "F1/"


def link(node, pin, expr, output=""):
    MEL.add_custom_input(node, pin)
    require(MEL.connect_material_expressions(expr, output, node, pin), "Pin " + pin)


def add(master, cls, **props):
    expr = MEL.create_material_expression(master, cls)
    require(expr, str(cls))
    for k, v in props.items():
        expr.set_editor_property(k, v)
    return expr


def controls(master, node, prefix, scalars):
    for channel in CHANNELS:
        tex = ASSETS.load_asset(F1 + "T_Gneiss_" + channel)
        require(isinstance(tex, ue.Texture2D), channel)
        name = prefix + channel + "Map"
        link(node, name, add(master, ue.MaterialExpressionTextureObjectParameter, parameter_name=name,
             group="Verdant surface", texture=tex, sampler_type=PROFILES[channel][1]))
    for key, value in scalars.items():
        link(node, key, add(master, ue.MaterialExpressionScalarParameter, parameter_name=key,
             group="Verdant surface", default_value=value))


def shelf(source, name, folder, tangent, output):
    master = TOOLS.duplicate_asset(name, folder, source)
    require(master and master != source, "Ledge copy")
    node = MEL.get_material_property_input_node(master, PROP.MP_BASE_COLOR)
    previous = MEL.get_material_property_input_node(master, PROP.MP_ROUGHNESS)
    require(node != MEL.get_material_property_input_node(source, PROP.MP_BASE_COLOR) and
            previous != MEL.get_material_property_input_node(source, PROP.MP_ROUGHNESS), "Shared node")
    Ridge.reviewed(node.get_editor_property("code"), Ridge.BED)
    require({"Point", "Wetness", "Pigment"} <= set(map(str, MEL.get_material_expression_input_names(node))),
            "Littoral inputs")
    require(previous.get_editor_property("code").strip() == "return .81-.39*saturate(Wetness);", "Roughness")
    for prop in (PROP.MP_NORMAL, PROP.MP_AMBIENT_OCCLUSION):
        require(not MEL.get_material_property_input_node(master, prop), "Occupied output")
    master.set_editor_property("tangent_space_normal", tangent)
    MEL.delete_material_expression(master, previous)
    node.set_editor_property("description", "Windward exposed shelf")

    link(node, "Edge", add(master, ue.MaterialExpressionVertexColor), "A")
    out = ue.CustomMaterialOutputType
    for name, prop, fmt in ((output+"Normal", PROP.MP_NORMAL, out.CMOT_FLOAT3),
                            (output+"AO", PROP.MP_AMBIENT_OCCLUSION, out.CMOT_FLOAT1),
                            (output+"Rough", PROP.MP_ROUGHNESS, out.CMOT_FLOAT1)):
        MEL.add_custom_output(node, name, fmt)
        require(MEL.connect_material_property(node, name, prop), name)
    return master, node


def ledge(source):
    master, node = shelf(source, "M_Ledge", FOLDER, False, "Shelf")
    link(node, "RidgeNormal", add(master, ue.MaterialExpressionVertexNormalWS))
    controls(master, node, "Va", Ridge.PARAMS)
    node.set_editor_property("code", Ridge.LEDGE)
    return master, Ridge.LEDGE


def shoulder(source):
    master = TOOLS.duplicate_asset("M_Shoulder", FOLDER, source)
    require(master and master != source, "Shoulder copy")
    node = MEL.get_material_property_input_node(master, PROP.MP_BASE_COLOR)
    require(node != MEL.get_material_property_input_node(source, PROP.MP_BASE_COLOR), "Shared stone node")
    for prop in (PROP.MP_NORMAL, PROP.MP_AMBIENT_OCCLUSION, PROP.MP_ROUGHNESS):
        require(node == MEL.get_material_property_input_node(master, prop), "F1 drift")
    code = Ridge.shoulder(node.get_editor_property("code"))
    node.set_editor_property("code", code)
    return master, code


def author(flag, folder, tasks):
    require(PROJECT.parent == STAGE and (PROJECT/"VASurfaces.uproject").is_file(), "Private project only")
    require({flag, "-unattended", "-RenderOffscreen"} <=
            set(ue.SystemLibrary.get_command_line().split()), "Use approved lease launch")
    for kind, *_ in tasks:
        for prefix in ("M_", "MI_"):
            available(folder, prefix + kind)
    for kind, src, build, instance in tasks:
        available(folder, "M_" + kind)
        source = require(ASSETS.load_asset(src), src)
        material, body = build(source)
        MEL.layout_material_expressions(material)
        errors = MEL.recompile_material(material)
        require(not errors, str(errors))
        require(ASSETS.save_loaded_asset(material, False), "Save " + kind)
        report(source)
        report(material)
        name = "MI_" + kind
        available(folder, name)
        if instance:
            stock = ASSETS.load_asset(instance)
            require(stock and stock.get_editor_property("parent") == source, "F1 instance")
            mi = TOOLS.duplicate_asset(name, folder, stock)
            require(mi and mi != stock, name)
        else:
            mi = TOOLS.create_asset(name, folder, ue.MaterialInstanceConstant,
                                    ue.MaterialInstanceConstantFactoryNew())
            require(mi, name)
        MEL.set_material_instance_parent(mi, material)
        MEL.update_material_instance(mi)
        require(mi.get_editor_property("parent") == material, name)
        require(ASSETS.save_loaded_asset(mi, False), "Save " + name)
        ue.log("VA_GRAPH %s %s" % (name, sha256(body.encode()).hexdigest()))

if __name__ == "__main__":
    author("-AuthorVerdantRidge", FOLDER, (("Ledge", Ridge.SKIN, ledge, None),
            ("Shoulder", F1+"M_Gneiss", shoulder, F1+"MI_Gneiss")))
    ue.log("VA_RIDGE_AUTHORED")

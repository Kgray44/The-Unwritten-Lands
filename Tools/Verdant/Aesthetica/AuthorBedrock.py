"""Two optional F4 parents, exact inherited controls, no game or map writes."""
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Bedrock
import Distance
import Ridge
from Author import ASSETS, MEL, PROP, TOOLS, require
from AuthorRidge import F1, add, author, controls, link, shelf

FLAGS = set(ue.SystemLibrary.get_command_line().split())
MODE = {name for name in ("-AuthorVerdantBedrock", "-AuthorVerdantDistance") if name in FLAGS}
require(len(MODE) == 1, "Select one independent authoring job")
DISTANCE = "-AuthorVerdantDistance" in MODE
FOLDER = Ridge.ROOT + ("F4B" if DISTANCE else "F4")
DUFF = F1 + "MI_Duff"


def ground(source):
    master = TOOLS.duplicate_asset("M_Bedrock", FOLDER, source)
    require(master and master != source and master.get_editor_property("tangent_space_normal"), "F1 copy")
    node = MEL.get_material_property_input_node(master, PROP.MP_BASE_COLOR)
    require(node != MEL.get_material_property_input_node(source, PROP.MP_BASE_COLOR), "Shared ground")
    for prop in (PROP.MP_NORMAL, PROP.MP_AMBIENT_OCCLUSION, PROP.MP_ROUGHNESS):
        require(node == MEL.get_material_property_input_node(master, prop), "F1 drift")
    code = Bedrock.bedrock(node.get_editor_property("code"))
    if DISTANCE:
        code = Distance.derive("Bedrock", code)
    controls(master, node, "Vc", Bedrock.PARAMS | {"CliffMix": 1.})
    node.set_editor_property("code", code)
    return master, code


def outcrop(source):
    master, node = shelf(source, "M_Outcrop", FOLDER, True, "Surface")
    floor = require(ASSETS.load_asset(DUFF), DUFF)
    shared = {key: MEL.get_material_instance_scalar_parameter_value(floor, key)
              for key in ("GrainRelief", "WetDarkening", "WetGloss")}
    tint = MEL.get_material_instance_vector_parameter_value(floor, "GroundTint")
    require(all(0. < x <= 1. for x in shared.values()), "Check wet parameters")
    require(min(tint.r,tint.g,tint.b) > 0., "Missing GroundTint")
    controls(master, node, "Vc", Bedrock.PARAMS | shared)
    link(node, "GroundTint", add(master, ue.MaterialExpressionVectorParameter,
         parameter_name="GroundTint", group="Verdant surface", default_value=tint))
    code = Distance.derive("Outcrop", Bedrock.OUTCROP) if DISTANCE else Bedrock.OUTCROP
    node.set_editor_property("code", code)
    ue.log(f"VA_MATCH {shared} GroundTint={tint} strength=" +
           str(MEL.get_material_instance_scalar_parameter_value(floor, "DetailStrength")))
    return master, code


author(next(iter(MODE)), FOLDER, (("Bedrock", F1+"M_Duff", ground, DUFF),
                                  ("Outcrop", Ridge.SKIN, outcrop, None)))
ue.log("VA_DISTANCE_AUTHORED" if DISTANCE else "VA_BEDROCK_AUTHORED")

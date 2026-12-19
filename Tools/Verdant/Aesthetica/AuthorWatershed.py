"""One V8-only ground instance. Private Entry project, no terrain writes."""
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Bedrock
import Ridge
import Surfaces
import Watershed
from Author import ASSETS, MEL, PROFILES, PROP, TOOLS, require
from AuthorRidge import F1, add, author, controls, link

FOLDER = Ridge.ROOT + "Valley"


def ground(source):
    master = TOOLS.duplicate_asset("M_Watershed", FOLDER, source)
    require(master and master != source and master.get_editor_property("tangent_space_normal"), "Duff copy")
    node = MEL.get_material_property_input_node(master, PROP.MP_BASE_COLOR)
    require(node and node != MEL.get_material_property_input_node(source, PROP.MP_BASE_COLOR), "Shared ground")
    for prop in (PROP.MP_NORMAL, PROP.MP_AMBIENT_OCCLUSION, PROP.MP_ROUGHNESS):
        require(node == MEL.get_material_property_input_node(master, prop), "F1 drift")
    code = Watershed.from_duff(node.get_editor_property("code"))
    bars = {k: v for k, v in Surfaces.BAR_PARAMS.items() if k != "ShingleRelief"}
    controls(master, node, "Vc", Bedrock.PARAMS | {"CliffMix": 1.} | bars | Watershed.PARAMS)
    for ch in Surfaces.CHANNELS:
        tex = ASSETS.load_asset(Ridge.ROOT+"F2/T_Shingle_"+ch)
        require(isinstance(tex, ue.Texture2D), ch)
        pin = "Vb"+ch+"Map"
        link(node, pin, add(master, ue.MaterialExpressionTextureObjectParameter, parameter_name=pin,
             group="Verdant surface", texture=tex, sampler_type=PROFILES[ch][1]))
    for index, pin in ((2, "RockUV"), (3, "SoilUV")):
        coord = add(master, ue.MaterialExpressionTextureCoordinate, coordinate_index=index)
        require(coord.get_editor_property("coordinate_index") == index, pin)
        link(node, pin, coord)
    node.set_editor_property("description", "Valley rock, forest soil and stream deposits")
    node.set_editor_property("code", code)
    return master, code


author("-AuthorVerdantWatershed", FOLDER, (("Watershed", F1+"M_Duff", ground, F1+"MI_Duff"),))
ue.log("VA_WATERSHED_AUTHORED")

"""Add the independent Wildwood master and instance in a private Entry project."""
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Catchment
import Ridge
from Author import MEL, PROP, TOOLS, require
from AuthorRidge import add, author, link

FOLDER = Ridge.ROOT+"Catchment"
PARENT = Ridge.ROOT+"Fracture/"


def ground(source):
    master = TOOLS.duplicate_asset("M_Catchment", FOLDER, source)
    require(master and master!=source and master.get_editor_property("tangent_space_normal"), "Fracture copy")
    node = MEL.get_material_property_input_node(master, PROP.MP_BASE_COLOR)
    require(node and node!=MEL.get_material_property_input_node(source, PROP.MP_BASE_COLOR), "Shared node")
    for prop in (PROP.MP_NORMAL, PROP.MP_AMBIENT_OCCLUSION, PROP.MP_ROUGHNESS):
        require(node==MEL.get_material_property_input_node(master, prop), "Ground graph changed")
    code = Catchment.derive(node.get_editor_property("code"))
    coord = add(master, ue.MaterialExpressionTextureCoordinate, coordinate_index=0)
    require(coord.get_editor_property("coordinate_index")==0, "Wildwood habitat UV")
    link(node, "HabitatUV", coord)
    for key, value in Catchment.PARAMS.items():
        link(node, key, add(master, ue.MaterialExpressionScalarParameter, parameter_name=key,
             group="Verdant surface", default_value=value))
    node.set_editor_property("code", code)
    node.set_editor_property("description", "Wildwood meadow, duff, dry strand and mineral exposures")
    return master, code


author("-AuthorVerdantCatchment", FOLDER,
       (("Catchment", PARENT+"M_Fracture", ground, PARENT+"MI_Fracture"),))
ue.log("VA_CATCHMENT_AUTHORED")

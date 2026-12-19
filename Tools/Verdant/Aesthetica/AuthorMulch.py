"""Private additive woodland parent, only after the Swale field passes review."""
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
import Mulch
from Author import ASSETS, MEL, OUTPUT, PROP, TOOLS, require
from AuthorRidge import add, author, link

SW = OUTPUT+"Swale/"
DEST = OUTPUT+"Mulch"


def woodland(source):
    field = require(ASSETS.load_asset(SW+"T_Swale_Field"),"Missing approved slope field")
    stock = require(ASSETS.load_asset(SW+"MI_Swale"),"Missing reviewed Swale instance")
    require(MEL.get_material_default_texture_parameter_value(source,"VrField")==field and
            MEL.get_material_instance_texture_parameter_value(stock,"VrField")==field,
            "Swale field mismatch")
    master = TOOLS.duplicate_asset("M_Mulch",DEST,source)
    require(master and master!=source and master.get_editor_property("tangent_space_normal"),"Swale copy")
    node = MEL.get_material_property_input_node(master,PROP.MP_BASE_COLOR)
    require(node and node!=MEL.get_material_property_input_node(source,PROP.MP_BASE_COLOR),"Shared node")
    for prop in (PROP.MP_NORMAL,PROP.MP_AMBIENT_OCCLUSION,PROP.MP_ROUGHNESS):
        require(node==MEL.get_material_property_input_node(master,prop),"Lost ground output")
    code = Mulch.derive(node.get_editor_property("code"))
    for key,value in Mulch.PARAMS.items():
        link(node,key,add(master,ue.MaterialExpressionScalarParameter,parameter_name=key,
             group="Verdant surface",default_value=value))
    node.set_editor_property("code",code)
    node.set_editor_property("description","Woodland floor and distant turf")
    return master,code


author("-AuthorVerdantMulch",DEST,(("Mulch",SW+"M_Swale",woodland,SW+"MI_Swale"),))
ue.log("VA_MULCH_AUTHORED")

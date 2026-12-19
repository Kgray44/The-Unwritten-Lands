"""Add a separately selectable ground without touching the Fracture pair."""
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
import Facies
import Ridge
from Author import MEL, PROP, TOOLS, require
from AuthorRidge import add, author, link

FOLDER = Ridge.ROOT+"Facies"
PARENT = Ridge.ROOT+"Fracture/"


def ground(source):
    master = TOOLS.duplicate_asset("M_Facies",FOLDER,source)
    require(master and master!=source and master.get_editor_property("tangent_space_normal"),"Fracture copy")
    node = MEL.get_material_property_input_node(master,PROP.MP_BASE_COLOR)
    require(node and node!=MEL.get_material_property_input_node(source,PROP.MP_BASE_COLOR),"Shared node")
    for prop in (PROP.MP_NORMAL,PROP.MP_AMBIENT_OCCLUSION,PROP.MP_ROUGHNESS):
        require(node==MEL.get_material_property_input_node(master,prop),"Ground graph changed")
    code = Facies.derive(node.get_editor_property("code"))
    for key,default in Facies.PARAMS.items():
        link(node,key,add(master,ue.MaterialExpressionScalarParameter,parameter_name=key,
             group="Verdant surface",default_value=default))
    node.set_editor_property("code",code)
    node.set_editor_property("description","Regional soil, mineral chips and fractured upland rock")
    return master,code


author("-AuthorVerdantFacies",FOLDER,(("Facies",PARENT+"M_Fracture",ground,PARENT+"MI_Fracture"),))
ue.log("VA_FACIES_AUTHORED")

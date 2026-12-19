"""Create only the two additive ForestFloor packages in an approved private project."""
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
import ForestFloor
from Author import ASSETS, MEL, OUTPUT, PROP, TOOLS, require
from AuthorRidge import add, author, link

BASE = OUTPUT+"Mulch/"
DEST = OUTPUT+"ForestFloor"


def floor(source):
    master = TOOLS.duplicate_asset("M_ForestFloor",DEST,source)
    require(master and master!=source and master.get_editor_property("tangent_space_normal"),"Mulch copy")
    node = MEL.get_material_property_input_node(master,PROP.MP_BASE_COLOR)
    require(node and node!=MEL.get_material_property_input_node(source,PROP.MP_BASE_COLOR),"Shared node")
    for prop in (PROP.MP_NORMAL,PROP.MP_AMBIENT_OCCLUSION,PROP.MP_ROUGHNESS):
        require(node==MEL.get_material_property_input_node(master,prop),"Lost ground output")
    code = ForestFloor.derive(node.get_editor_property("code"))
    for key,value in ForestFloor.PARAMS.items():
        link(node,key,add(master,ue.MaterialExpressionScalarParameter,parameter_name=key,
             group="Verdant surface",default_value=value))
    node.set_editor_property("code",code)
    node.set_editor_property("description","Moss, litter and local organic cover")
    return master,code


author("-AuthorVerdantForestFloor",DEST,(("ForestFloor",BASE+"M_Mulch",floor,BASE+"MI_Mulch"),))
trial = require(ASSETS.load_asset(DEST+"/MI_ForestFloor"),"Missing trial instance")
require(MEL.get_material_instance_scalar_parameter_value(trial,"ForestFloorMix")==1.,"Trial inactive")
ue.log("VA_FOREST_FLOOR_AUTHORED")

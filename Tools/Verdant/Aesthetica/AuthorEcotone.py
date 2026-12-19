"""Create only the two additive Ecotone packages in an approved private project."""
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
import Ecotone
from Author import ASSETS, MEL, OUTPUT, PROP, TOOLS, require
from AuthorRidge import add, author, link

BASE = OUTPUT+"Mulch/"
DEST = OUTPUT+"Ecotone"


def floor(source):
    master = TOOLS.duplicate_asset("M_Ecotone",DEST,source)
    require(master and master!=source and master.get_editor_property("tangent_space_normal"),"Mulch copy")
    node = MEL.get_material_property_input_node(master,PROP.MP_BASE_COLOR)
    require(node and node!=MEL.get_material_property_input_node(source,PROP.MP_BASE_COLOR),"Shared node")
    for prop in (PROP.MP_NORMAL,PROP.MP_AMBIENT_OCCLUSION,PROP.MP_ROUGHNESS):
        require(node==MEL.get_material_property_input_node(master,prop),"Lost ground output")
    code = Ecotone.derive(node.get_editor_property("code"))
    for key,value in Ecotone.PARAMS.items():
        link(node,key,add(master,ue.MaterialExpressionScalarParameter,parameter_name=key,
             group="Verdant surface",default_value=value))
    node.set_editor_property("code",code)
    node.set_editor_property("description","Meadow and measured forest floor")
    return master,code


author("-AuthorVerdantEcotone",DEST,(("Ecotone",BASE+"M_Mulch",floor,BASE+"MI_Mulch"),))
trial = require(ASSETS.load_asset(DEST+"/MI_Ecotone"),"Missing trial instance")
require(MEL.get_material_instance_scalar_parameter_value(trial,"EcotoneMix")==1.,"Trial inactive")
ue.log("VA_ECOTONE_AUTHORED")

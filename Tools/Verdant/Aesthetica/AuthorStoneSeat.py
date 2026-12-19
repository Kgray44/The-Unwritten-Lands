"""Opt-in Gneiss derivative. Run only in an admitted private Entry project."""
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
import Ridge
import StoneSeat
from Author import ASSETS, MEL, PROFILES, PROP, TOOLS, require
from AuthorRidge import F1, add, author, link

FOLDER = Ridge.ROOT+"StoneSeat"


def stone(source):
    master = TOOLS.duplicate_asset("M_StoneSeat",FOLDER,source)
    require(master and master!=source and not master.get_editor_property("tangent_space_normal"),"Gneiss copy")
    node = MEL.get_material_property_input_node(master,PROP.MP_BASE_COLOR)
    require(node and node!=MEL.get_material_property_input_node(source,PROP.MP_BASE_COLOR),"Shared node")
    for prop in (PROP.MP_NORMAL,PROP.MP_AMBIENT_OCCLUSION,PROP.MP_ROUGHNESS):
        require(node==MEL.get_material_property_input_node(master,prop),"Gneiss connectivity")
    code = StoneSeat.derive(node.get_editor_property("code"))
    typed = ASSETS.load_asset(F1+"T_Gneiss_ORH")
    require(isinstance(typed,ue.Texture2D) and not typed.get_editor_property("srgb"),"Linear source")
    link(node,"SeatGrid",add(master,ue.MaterialExpressionTextureObjectParameter,parameter_name="SeatGrid",
         group="Verdant surface",texture=typed,sampler_type=PROFILES["ORH"][1]))
    link(node,"SeatOrigin",add(master,ue.MaterialExpressionVectorParameter,parameter_name="SeatOrigin",
         group="Verdant surface",default_value=ue.LinearColor(0.,0.,0.,0.)))
    for key,value in StoneSeat.PARAMS.items():
        link(node,key,add(master,ue.MaterialExpressionScalarParameter,parameter_name=key,
             group="Verdant surface",default_value=value))
    node.set_editor_property("code",code)
    node.set_editor_property("description","Fitted dry boulder bases and lichen at moist contacts")
    return master,code


author("-AuthorVerdantStoneSeat",FOLDER,(("StoneSeat",F1+"M_Gneiss",stone,F1+"MI_Gneiss"),))
ue.log("VA_STONE_SEAT_AUTHORED")

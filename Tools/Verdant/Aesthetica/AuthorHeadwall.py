"""Independent private controls. Each produces a new master and a new instance."""
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
import Headwall
from Author import MEL, OUTPUT, PROP, TOOLS, require
from AuthorRidge import author

RECIPES = {
    "Foliation":("F1","Gneiss",False,Headwall.foliation),
    "Regolith":("Litter","Litter",True,Headwall.regolith),
}


def create(kind,source):
    _,_,tangent,recipe=RECIPES[kind]
    original=MEL.get_material_property_input_node(source,PROP.MP_BASE_COLOR)
    code=recipe(original.get_editor_property("code"))
    master=TOOLS.duplicate_asset("M_"+kind,OUTPUT+kind,source)
    require(master and master!=source and master.get_editor_property("tangent_space_normal")==tangent,
            "Ground or stone copy")
    node=MEL.get_material_property_input_node(master,PROP.MP_BASE_COLOR)
    require(node and node!=original,"Shared expression")
    for prop in (PROP.MP_NORMAL,PROP.MP_AMBIENT_OCCLUSION,PROP.MP_ROUGHNESS):
        require(node==MEL.get_material_property_input_node(master,prop),"Lost output")
    node.set_editor_property("code",code)
    node.set_editor_property("description",kind)
    return master,code


flags=set(ue.SystemLibrary.get_command_line().split())
kind,=[k for k in RECIPES if "-AuthorVerdant"+k in flags]
edition,base,_,_=RECIPES[kind]
folder=OUTPUT+edition+"/"
author("-AuthorVerdant"+kind,OUTPUT+kind,
       ((kind,folder+"M_"+base,lambda src:create(kind,src),folder+"MI_"+base),))
ue.log("VA_"+kind.upper()+"_AUTHORED")

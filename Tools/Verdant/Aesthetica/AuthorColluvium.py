"""Optional separate upland trial over Mulch. Never edits a working package."""
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
import Colluvium
from Author import ASSETS, MEL, OUTPUT, PROP, TOOLS, require
from AuthorRidge import add, author, link

BASE = OUTPUT+"Mulch/"
DEST = OUTPUT+"Colluvium"


def sediment(source):
    master = TOOLS.duplicate_asset("M_Colluvium",DEST,source)
    require(master and master!=source and master.get_editor_property("tangent_space_normal"),"Mulch copy")
    node = MEL.get_material_property_input_node(master,PROP.MP_BASE_COLOR)
    require(node and node!=MEL.get_material_property_input_node(source,PROP.MP_BASE_COLOR),"Shared node")
    for prop in (PROP.MP_NORMAL,PROP.MP_AMBIENT_OCCLUSION,PROP.MP_ROUGHNESS):
        require(node==MEL.get_material_property_input_node(master,prop),"Lost ground output")
    code = Colluvium.derive(node.get_editor_property("code"))
    uv = add(master,ue.MaterialExpressionTextureCoordinate,coordinate_index=3)
    require(uv.get_editor_property("coordinate_index")==3,"Use the existing UV3")
    load = add(master,ue.MaterialExpressionCustom,description="Separate fines and talus",
               output_type=ue.CustomMaterialOutputType.CMOT_FLOAT2)
    link(load,"DepositUV",uv)
    load.set_editor_property("code",Colluvium.VERTEX)
    vary = add(master,ue.MaterialExpressionVertexInterpolator)
    require(MEL.connect_material_expressions(load,"",vary,"VS"),"Vertex cover input")
    link(node,"VuCover",vary)
    for key,value in Colluvium.PARAMS.items():
        link(node,key,add(master,ue.MaterialExpressionScalarParameter,parameter_name=key,
             group="Verdant surface",default_value=value))
    node.set_editor_property("code",code)
    node.set_editor_property("description","Woodland floor and mixed deposits")
    return master,code


author("-AuthorVerdantColluvium",DEST,(("Colluvium",BASE+"M_Mulch",sediment,BASE+"MI_Mulch"),))
trial = require(ASSETS.load_asset(DEST+"/MI_Colluvium"),"Missing trial instance")
require(MEL.get_material_instance_scalar_parameter_value(trial,"ColluviumMix")==1.,"Trial inactive")
ue.log("VA_COLLUVIUM_AUTHORED")

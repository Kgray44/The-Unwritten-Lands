"""Private derivative only. Preserve the Escarpment package and all its textures."""
from hashlib import sha256
import json
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
import Fracture
import Ridge
from Author import MEL, PROFILES, PROJECT, PROP, TOOLS, require, texture
from AuthorRidge import add, author, link

FOLDER = Ridge.ROOT+"Fracture"
PARENT = Ridge.ROOT+"Escarpment/"


def ground(source):
    data = json.loads(Path(__file__).with_name("Fracture.json").read_text())
    path = PROJECT/"Tests/Verdant/Aesthetica/Generated/Fracture/T_Fracture_Field.tga"
    require(data["name"]==path.name and data["size_px"]==2048 and
            sha256(path.read_bytes()).hexdigest()==data["sha256"],"Fracture source drift")
    master = TOOLS.duplicate_asset("M_Fracture",FOLDER,source)
    require(master and master!=source and master.get_editor_property("tangent_space_normal"),"Escarpment copy")
    node = MEL.get_material_property_input_node(master,PROP.MP_BASE_COLOR)
    require(node and node!=MEL.get_material_property_input_node(source,PROP.MP_BASE_COLOR),"Shared node")
    for prop in (PROP.MP_NORMAL,PROP.MP_AMBIENT_OCCLUSION,PROP.MP_ROUGHNESS):
        require(node==MEL.get_material_property_input_node(master,prop),"Cliff graph changed")
    code = Fracture.derive(node.get_editor_property("code"))
    field = texture("Fracture","Field","Fracture",size=2048)
    require(not field.get_editor_property("compression_no_alpha"),"Missing visibility")
    link(node,"VgField",add(master,ue.MaterialExpressionTextureObjectParameter,parameter_name="VgField",
         group="Verdant surface",texture=field,sampler_type=PROFILES["Field"][1]))
    for key,default in Fracture.PARAMS.items():
        link(node,key,add(master,ue.MaterialExpressionScalarParameter,parameter_name=key,
             group="Verdant surface",default_value=default))
    node.set_editor_property("code",code)
    node.set_editor_property("description","Rock chips, short joints and weathered exposures")
    return master,code


author("-AuthorVerdantFracture",FOLDER,(("Fracture",PARENT+"M_Escarpment",ground,PARENT+"MI_Escarpment"),))
ue.log("VA_FRACTURE_AUTHORED")

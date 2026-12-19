"""Private walking-scale material, preserving the isolated Litter control."""
from hashlib import sha256
import json
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
import Ridge
import SodLayer
from Author import MEL, PROFILES, PROJECT, PROP, TOOLS, require, texture
from AuthorRidge import add, author, link

FOLDER = Ridge.ROOT+"Sod"
PARENT = Ridge.ROOT+"Litter/"


def ground(source):
    data = json.loads(Path(__file__).with_name("Sod.json").read_text())
    path = PROJECT/"Tests/Verdant/Aesthetica/Generated/Sod/T_Sod_Field.tga"
    require(data["name"]==path.name and data["size_px"]==1024 and data["width_mm"]==6400.
            and sha256(path.read_bytes()).hexdigest()==data["sha256"],"Root mat source")
    master = TOOLS.duplicate_asset("M_Sod",FOLDER,source)
    require(master and master!=source and master.get_editor_property("tangent_space_normal"),"Litter copy")
    node = MEL.get_material_property_input_node(master,PROP.MP_BASE_COLOR)
    require(node and node!=MEL.get_material_property_input_node(source,PROP.MP_BASE_COLOR),"Shared node")
    for prop in (PROP.MP_NORMAL,PROP.MP_AMBIENT_OCCLUSION,PROP.MP_ROUGHNESS):
        require(node==MEL.get_material_property_input_node(master,prop),"Lost ground output")
    code = SodLayer.derive(node.get_editor_property("code"))
    field = texture("Sod","Field","Sod",size=1024)
    require(not field.get_editor_property("compression_no_alpha"),"Missing height")
    link(node,"VsField",add(master,ue.MaterialExpressionTextureObjectParameter,parameter_name="VsField",
         group="Verdant surface",texture=field,sampler_type=PROFILES["Field"][1]))
    for key,value in SodLayer.PARAMS.items():
        link(node,key,add(master,ue.MaterialExpressionScalarParameter,parameter_name=key,
             group="Verdant surface",default_value=value))
    node.set_editor_property("code",code)
    node.set_editor_property("description","Turf, roots, broken soil and forest litter")
    return master,code


author("-AuthorVerdantSod",FOLDER,(("Sod",PARENT+"M_Litter",ground,PARENT+"MI_Litter"),))
ue.log("VA_SOD_AUTHORED")

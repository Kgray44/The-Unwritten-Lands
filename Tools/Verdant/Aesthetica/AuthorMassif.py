"""Private UE 5.9 dry cliff study. Never modify Mulch or the island."""
from hashlib import sha256
import json
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
import Massif
from Author import ASSETS, MEL, OUTPUT, PROFILES, PROJECT, PROP, TOOLS, require, texture
from AuthorRidge import add, author, link

BASE = OUTPUT+"Mulch/"
DEST = OUTPUT+"Massif"


def cliff(source):
    data = json.loads(Path(__file__).with_name("Massif.json").read_text())
    path = PROJECT/"Tests/Verdant/Aesthetica/Generated/Massif/T_Massif_Field.tga"
    require(data["name"]==path.name and sha256(path.read_bytes()).hexdigest()==data["sha256"],
            "Unverified rock section")
    stock = require(ASSETS.load_asset(BASE+"MI_Mulch"),"Missing Mulch instance")
    for key,name in (("VrField","Swale/T_Swale_Field"),("VgField","Fracture/T_Fracture_Field")):
        prior = require(ASSETS.load_asset(OUTPUT+name),name)
        require(MEL.get_material_default_texture_parameter_value(source,key)==prior and
                MEL.get_material_instance_texture_parameter_value(stock,key)==prior,key)
        for axis in ("address_x","address_y"):
            require(prior.get_editor_property(axis)==ue.TextureAddress.TA_WRAP,key+" wrap")
    master = TOOLS.duplicate_asset("M_Massif",DEST,source)
    require(master and master!=source and master.get_editor_property("tangent_space_normal"),"Mulch copy")
    node = MEL.get_material_property_input_node(master,PROP.MP_BASE_COLOR)
    require(node and node!=MEL.get_material_property_input_node(source,PROP.MP_BASE_COLOR),"Shared node")
    for prop in (PROP.MP_NORMAL,PROP.MP_AMBIENT_OCCLUSION,PROP.MP_ROUGHNESS):
        require(node==MEL.get_material_property_input_node(master,prop),"Lost ground output")
    code = Massif.derive(node.get_editor_property("code"))
    field = texture("Massif","Field","Massif")
    require(not field.get_editor_property("compression_no_alpha"),"Lost ambient visibility")
    link(node,"VxField",add(master,ue.MaterialExpressionTextureObjectParameter,parameter_name="VxField",
         group="Verdant surface",texture=field,sampler_type=PROFILES["Field"][1]))
    for key,value in Massif.PARAMS.items():
        link(node,key,add(master,ue.MaterialExpressionScalarParameter,parameter_name=key,
             group="Verdant surface",default_value=value))
    node.set_editor_property("code",code)
    node.set_editor_property("description","Woodland floor and folded cliff exposure")
    return master,code


author("-AuthorVerdantMassif",DEST,(("Massif",BASE+"M_Mulch",cliff,BASE+"MI_Mulch"),))
trial = require(ASSETS.load_asset(DEST+"/MI_Massif"),"Missing trial instance")
for key,value in Massif.PARAMS.items():
    require(MEL.get_material_instance_scalar_parameter_value(trial,key)==value,key)
require(MEL.get_material_instance_texture_parameter_value(trial,"VxField")==
        require(ASSETS.load_asset(DEST+"/T_Massif_Field"),"Missing trial field"),"Massif binding")
ue.log("VA_MASSIF_AUTHORED")

"""Private landscape-scale material, preserving the isolated Litter control."""
from hashlib import sha256
import json
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
import Ridge
import DriftLayer
from Author import MEL, PROFILES, PROJECT, PROP, TOOLS, require, texture
from AuthorRidge import add, author, link

FOLDER = Ridge.ROOT+"Drift"
PARENT = Ridge.ROOT+"Litter/"


def ground(source):
    data = json.loads(Path(__file__).with_name("Drift.json").read_text())
    path = PROJECT/"Tests/Verdant/Aesthetica/Generated/Drift/T_Drift_Field.tga"
    require(data["name"]==path.name and data["size_px"]==512 and data["width_mm"]==153600.
            and sha256(path.read_bytes()).hexdigest()==data["sha256"],"Mineral field source")
    master = TOOLS.duplicate_asset("M_Drift",FOLDER,source)
    require(master and master!=source and master.get_editor_property("tangent_space_normal"),"Litter copy")
    node = MEL.get_material_property_input_node(master,PROP.MP_BASE_COLOR)
    require(node and node!=MEL.get_material_property_input_node(source,PROP.MP_BASE_COLOR),"Shared node")
    for prop in (PROP.MP_NORMAL,PROP.MP_AMBIENT_OCCLUSION,PROP.MP_ROUGHNESS):
        require(node==MEL.get_material_property_input_node(master,prop),"Lost ground output")
    code = DriftLayer.derive(node.get_editor_property("code"))
    field = texture("Drift","Field","Drift",size=512)
    require(not field.get_editor_property("compression_no_alpha"),"Missing slope")
    link(node,"VrField",add(master,ue.MaterialExpressionTextureObjectParameter,parameter_name="VrField",
         group="Verdant surface",texture=field,sampler_type=PROFILES["Field"][1]))
    for key,value in DriftLayer.PARAMS.items():
        link(node,key,add(master,ue.MaterialExpressionScalarParameter,parameter_name=key,
             group="Verdant surface",default_value=value))
    node.set_editor_property("code",code)
    node.set_editor_property("description","Landscape mineral patches and buried channels")
    return master,code


author("-AuthorVerdantDrift",FOLDER,(("Drift",PARENT+"M_Litter",ground,PARENT+"MI_Litter"),))
ue.log("VA_DRIFT_AUTHORED")

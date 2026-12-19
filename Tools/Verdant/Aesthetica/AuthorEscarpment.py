"""Add a separate 24 m fracture field and material on a verified V8 copy."""
from hashlib import sha256
import json
from pathlib import Path
import sys
import unreal as ue

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Escarpment
import Ridge
from Author import MEL, PROFILES, PROJECT, PROP, TOOLS, require, texture
from AuthorRidge import add, author, link

FOLDER = Ridge.ROOT+"Escarpment"
VALLEY = Ridge.ROOT+"Valley/"


def ground(source):
    data = json.loads(Path(__file__).with_name("Escarpment.json").read_text())
    path = PROJECT/"Tests/Verdant/Aesthetica/Generated/Escarpment/T_Fissure_Field.tga"
    require(data["name"] == path.name and sha256(path.read_bytes()).hexdigest() == data["sha256"],
            "Unverified cliff field")
    master = TOOLS.duplicate_asset("M_Escarpment", FOLDER, source)
    require(master and master != source and master.get_editor_property("tangent_space_normal"), "V8 copy")
    node = MEL.get_material_property_input_node(master, PROP.MP_BASE_COLOR)
    require(node and node != MEL.get_material_property_input_node(source, PROP.MP_BASE_COLOR), "Shared node")
    for prop in (PROP.MP_NORMAL, PROP.MP_AMBIENT_OCCLUSION, PROP.MP_ROUGHNESS):
        require(node == MEL.get_material_property_input_node(master, prop), "V8 drift")
    code = Escarpment.derive(node.get_editor_property("code"))
    field = texture("Fissure", "Field", "Escarpment")
    require(not field.get_editor_property("compression_no_alpha"), "Ambient visibility was discarded")
    link(node, "VfField", add(master, ue.MaterialExpressionTextureObjectParameter, parameter_name="VfField",
         group="Verdant surface", texture=field, sampler_type=PROFILES["Field"][1]))
    for key, default in Escarpment.PARAMS.items():
        link(node, key, add(master, ue.MaterialExpressionScalarParameter, parameter_name=key,
             group="Verdant surface", default_value=default))
    node.set_editor_property("code", code)
    node.set_editor_property("description", "Valley rock section, forest soil and stream deposits")
    return master, code


author("-AuthorVerdantEscarpment", FOLDER, (("Escarpment", VALLEY+"M_Watershed",
       ground, VALLEY+"MI_Watershed"),))
ue.log("VA_ESCARPMENT_AUTHORED")

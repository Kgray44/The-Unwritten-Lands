"""Private additive Wildwood trial. Requires the exact two metric litter atlases."""
from hashlib import sha256
import json
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
import LitterLayer
import Ridge
from Author import MEL, PROFILES, PROJECT, PROP, TOOLS, require, texture
from AuthorRidge import add, author, link

FOLDER = Ridge.ROOT+"Litter"
PARENT = Ridge.ROOT+"Catchment/"


def ground(source):
    manifest = json.loads(Path(__file__).with_name("Litter.json").read_text())
    files = manifest["files"]
    require(manifest["size_px"]==2048 and manifest["span_mm"]==840. and manifest["apron_px"]==32,
            "Litter atlas layout")
    for key in ("Pigment","Field"):
        name = "T_Litter_"+key+".tga"
        path = PROJECT/"Tests/Verdant/Aesthetica/Generated/Litter"/name
        require(path.stat().st_size==files[name]["bytes"] and
                sha256(path.read_bytes()).hexdigest()==files[name]["sha256"],"Source drift "+key)
    master = TOOLS.duplicate_asset("M_Litter",FOLDER,source)
    require(master and master!=source and master.get_editor_property("tangent_space_normal"),"Catchment copy")
    node = MEL.get_material_property_input_node(master,PROP.MP_BASE_COLOR)
    require(node and node!=MEL.get_material_property_input_node(source,PROP.MP_BASE_COLOR),"Shared node")
    for prop in (PROP.MP_NORMAL,PROP.MP_AMBIENT_OCCLUSION,PROP.MP_ROUGHNESS):
        require(node==MEL.get_material_property_input_node(master,prop),"Ground connectivity")
    code = LitterLayer.derive(node.get_editor_property("code"))
    # Both are explicitly linear BC7 RGBA. The atlas is only a typed default
    # for the transient canopy input, disabled by the separate validity bit.
    PROFILES["Pigment"] = PROFILES["Field"]
    pigment = texture("Litter","Pigment","Litter",size=2048)
    field = texture("Litter","Field","Litter",size=2048)
    for pin,tex in zip(LitterLayer.MAPS,(field,pigment,field)):
        require(not tex.get_editor_property("compression_no_alpha"),"Missing alpha "+pin)
        link(node,pin,add(master,ue.MaterialExpressionTextureObjectParameter,parameter_name=pin,
             group="Verdant surface",texture=tex,sampler_type=PROFILES["Field"][1]))
    link(node,"VlOrigin",add(master,ue.MaterialExpressionVectorParameter,parameter_name="VlOrigin",
         group="Verdant surface",default_value=ue.LinearColor(0.,0.,0.,0.)))
    for key,value in LitterLayer.PARAMS.items():
        link(node,key,add(master,ue.MaterialExpressionScalarParameter,parameter_name=key,
             group="Verdant surface",default_value=value))
    node.set_editor_property("code",code)
    node.set_editor_property("description","Forest litter, old spruce needles, meadow thatch and damp organics")
    return master,code


author("-AuthorVerdantLitter",FOLDER,(("Litter",PARENT+"M_Catchment",ground,PARENT+"MI_Catchment"),))
ue.log("VA_LITTER_AUTHORED")

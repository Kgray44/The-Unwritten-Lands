"""One additive Wildwood extension in a guarded content-only project."""
from hashlib import sha256
import json
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
import BermLayer
import Understory
import SwaleLayer
from Author import (CHANNELS, MEL, OUTPUT, PROFILES, PROJECT, PROP, STAGE, TOOLS,
                    available, require, texture)
from AuthorRidge import add, author, link


def maps(kind,channels):
    data = json.loads(Path(__file__).with_name(kind+".json").read_text())
    size,span = {"Granofels":(1024,1280),"Berm":(1024,3840),"Swale":(512,153600)}[kind]
    require(data["size_px"]==size and data["width_mm"]==span,"Metric texture")
    if kind=="Swale":
        require(data["slope_decode"]==.8,"Slope units")
    for ch in channels:
        name = "T_"+kind+"_"+ch
        available(OUTPUT+kind,name)
        path = PROJECT/"Tests/Verdant/Aesthetica/Generated"/kind/(name+".tga")
        digest = data["files"][path.name] if kind=="Granofels" else data
        require(sha256(path.read_bytes()).hexdigest()==digest["sha256"],"Texture input "+name)
    return {ch:texture(kind,ch,kind,size=size) for ch in channels}


def ground(kind,source):
    master = TOOLS.duplicate_asset("M_"+kind,OUTPUT+kind,source)
    require(master and master!=source and master.get_editor_property("tangent_space_normal"),"Ground copy")
    node = MEL.get_material_property_input_node(master,PROP.MP_BASE_COLOR)
    require(node and node!=MEL.get_material_property_input_node(source,PROP.MP_BASE_COLOR),"Shared node")
    for prop in (PROP.MP_NORMAL,PROP.MP_AMBIENT_OCCLUSION,PROP.MP_ROUGHNESS):
        require(node==MEL.get_material_property_input_node(master,prop),"Lost ground output")
    recipe = {"Understory":Understory, "Berm":BermLayer, "Swale":SwaleLayer}[kind]
    code = recipe.derive(node.get_editor_property("code"))
    if kind in ("Berm","Swale"):
        key = "VoField" if kind=="Berm" else "VrField"
        field = maps(kind,("Field",))["Field"]
        require(not field.get_editor_property("compression_no_alpha"),"Missing fourth channel")
        link(node,key,add(master,ue.MaterialExpressionTextureObjectParameter,parameter_name=key,
             group="Verdant surface",texture=field,sampler_type=PROFILES["Field"][1]))
    for key,value in recipe.PARAMS.items():
        link(node,key,add(master,ue.MaterialExpressionScalarParameter,parameter_name=key,
             group="Verdant surface",default_value=value))
    node.set_editor_property("code",code)
    node.set_editor_property("description",{"Understory":"Woodland humus","Berm":"Dry storm beach",
                                            "Swale":"Distant soil relief"}[kind])
    return master,code


def main():
    require(PROJECT.parent==STAGE and (PROJECT/"VASurfaces.uproject").is_file(),"Private project only")
    flags = set(ue.SystemLibrary.get_command_line().split())
    require({"-unattended","-RenderOffscreen"}<=flags,"Offscreen lease only")
    kind, = [k for k in ("Granofels","Understory","Berm","Swale") if "-AuthorVerdant"+k in flags]
    if kind=="Granofels":
        maps(kind,CHANNELS)
    else:
        base = "Litter" if kind=="Swale" else "Drift"
        parent = OUTPUT+base+"/"
        author("-AuthorVerdant"+kind,OUTPUT+kind,
               ((kind,parent+"M_"+base,lambda src:ground(kind,src),parent+"MI_"+base),))
    ue.log("VA_"+kind.upper()+"_AUTHORED")


main()

"""Exact native material source admission and generation-independent wire witness."""
import json
from pathlib import Path
from StudioGroundInputs import verify_stage,sha
CACHE=Path(r"D:\UnwrittenLands\StudioRockSurfaceCC0-20261225")
FOLDER="/Game/Foundry/StudioTerrain/TileableRock"
MASTER=FOLDER+"/M_WildwoodStudioGroundTileableRock"
INSTANCE=FOLDER+"/MI_WildwoodStudioGroundTileableRock"
PLAN=Path(__file__).with_name("StudioTileableRockSource.json")
def verify_sources(root):
    assert root.name=="WildwoodStudioTileableRockAuthor" and root.parent==Path(r"D:\UnwrittenLands")
    base=verify_stage(root);plan=json.loads(PLAN.read_bytes());prov=json.loads((CACHE/"provenance.json").read_bytes())
    assert sha(CACHE/"provenance.json")==plan["provenance_sha256"] and prov["license"]=="CC0" and prov["scale_m"]==3 and prov["resolution"]==2048
    assert sha(CACHE/"provider-info.json")==prov["provider_metadata_sha256"] and sha(CACHE/"provider-files.json")==prov["provider_files_sha256"]
    for row in [*prov["raw"].values(),prov["packed_orh"]]:
        f=CACHE/row["file"];assert f.is_file() and f.stat().st_size==row["bytes"] and sha(f)==row["sha256"]
    bindings={**base["texture_bindings"],**{k:FOLDER+"/"+v["name"] for k,v in plan["bindings"].items()}}
    assert len(bindings)==15 and sum(bindings[k]!=base["texture_bindings"][k] for k in bindings)==3
    return base,plan,bindings
# Imported 2K CC0 source channels are not inherited from the old atlas label.
# This proof was measured across all 4,194,304 pixels per channel from the
# provider's lossless source PNGs and the exact packed input.
CHANNEL_PROOF_SHA="8895eefe09c3488d69a52d6a8ef94d71d957034722e3dad2692240ab0af0b953"
def effective_rock_sources(base,plan,bindings):
    proof_path=CACHE/"channel-proof.json"
    assert sha(proof_path)==CHANNEL_PROOF_SHA
    channels=json.loads(proof_path.read_bytes());prov=json.loads((CACHE/"provenance.json").read_bytes())
    assert channels["status"]=="ACTUAL_CC0_ORH_CHANNEL_BYTES_VERIFIED" and channels["source_provenance_sha256"]==plan["provenance_sha256"]
    assert channels["pixels_per_channel"]==4194304 and channels["mismatch_pixels"]=={"R":0,"G":0,"B":0}
    assert channels["provider_arm_sha256"]==prov["raw"]["arm"]["sha256"] and channels["provider_displacement_sha256"]==prov["raw"]["Displacement"]["sha256"] and channels["packed_orh_sha256"]==prov["packed_orh"]["sha256"]
    assert bindings["RockORH"]==FOLDER+"/T_MossyRockORH" and not channels["physical_displacement"] and not channels["metal_channel_used"]
    rock={"asset":"mossy_rock","license":"CC0","source_page":plan["source_page"],"material_binding":bindings["RockORH"],"source_resolution":2048,"scale_m":3.0,
          "channel_proof_sha256":CHANNEL_PROOF_SHA,"provider_arm_source_file":prov["raw"]["arm"]["file"],"provider_arm_sha256":channels["provider_arm_sha256"],
          "provider_displacement_source_file":prov["raw"]["Displacement"]["file"],"provider_displacement_sha256":channels["provider_displacement_sha256"],
          "packed_orh_source_file":prov["packed_orh"]["file"],"packed_orh_sha256":channels["packed_orh_sha256"],"channels":channels["actual_equal_pixel_channels"],
          "mismatch_pixels":channels["mismatch_pixels"],"metal_channel_used":False,"physical_displacement":False}
    return {**base["height_provenance"],"Rock":rock}

def verify_wires(u,lib,master,custom,params,textures):
    names=[str(x) for x in lib.get_material_expression_input_names(custom)]
    nodes=list(lib.get_inputs_for_material_expression(master,custom));outputs=[str(x) for x in lib.get_input_node_output_names_for_material_expression(custom)]
    expected={"UV0","Moisture","Canopy","Rock","Exposure",*params,*textures}
    assert len(names)==len(nodes)==len(outputs)==len(expected)==23 and set(names)==expected
    pins={"Moisture":"R","Canopy":"G","Rock":"B","Exposure":"A"}
    for name,node,pin in zip(names,nodes,outputs):
        assert node is not None,name
        if name=="UV0":assert isinstance(node,u.MaterialExpressionTextureCoordinate) and node.get_editor_property("coordinate_index")==0
        elif name in pins:assert isinstance(node,u.MaterialExpressionVertexColor) and pin==pins[name]
        elif name in params:assert isinstance(node,u.MaterialExpressionScalarParameter) and str(node.get_editor_property("parameter_name"))==name and abs(node.get_editor_property("default_value")-params[name])<1e-5
        else:assert isinstance(node,u.MaterialExpressionTextureObjectParameter) and str(node.get_editor_property("parameter_name"))==name and node.get_editor_property("texture")==textures[name]
    return {name:{"node":node.get_class().get_name(),"output":pin} for name,node,pin in zip(names,nodes,outputs)}
def check_texture(u,tex,name,path):
    assert isinstance(tex,u.Texture2D) and tex.get_path_name()==path+"."+path.rsplit("/",1)[-1]
    assert tex.get_editor_property("srgb")==name.endswith("Base")
    if name.endswith("Normal"):assert tex.get_editor_property("compression_settings")==u.TextureCompressionSettings.TC_NORMALMAP
    elif name.endswith("ORH"):assert tex.get_editor_property("compression_settings")==u.TextureCompressionSettings.TC_MASKS
    assert tex.get_editor_property("address_x")==u.TextureAddress.TA_WRAP and tex.get_editor_property("address_y")==u.TextureAddress.TA_WRAP

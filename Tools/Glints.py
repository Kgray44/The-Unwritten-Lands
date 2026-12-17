"""Trial smooth interpolated normals inland. Preserve displaced normals near the sea."""
from DriftingWake import candidate
from Estuary import displacement, shade
from RillMaterial import surface_code
from Streamers import streamers


def glints(source,rings):
    source=source.replace("\r","")
    expected=streamers(candidate(shade(surface_code(rings)),rings),rings)
    marker="SurfaceNormal = normalize(float3(normal.xy-slope,max(normal.z,.25)));"
    if source!=expected or source.count(marker)!=1:
        raise ValueError("Review changed creek material before isolating normals")
    return source.replace(marker, """// Use the same averaged normals as the generated mesh inland.
    // Retain the displaced triangle slopes wherever swash can deform it.
    float3 inlandNormal = Parameters.TangentToWorld[2];
    float inland = smoothstep(.69,1.45,-ChannelUV.x);
    normal = lerp(normal,inlandNormal,inland);
    """+marker)


def create():
    import unreal as u
    from CoastMaterials import ROOT,MEL
    from Spindrift import assets,tools,finish
    from Wash import RINGS
    colour=u.MaterialProperty.MP_BASE_COLOR
    offset=u.MaterialProperty.MP_WORLD_POSITION_OFFSET
    node=lambda m,p:MEL.get_material_property_input_node(m,p)
    read=lambda m,p:node(m,p).get_editor_property("code").replace("\r","")
    base=assets.load_asset(ROOT+"/M_CreekStreamers")
    assert read(base,offset)==displacement()
    name="M_CreekGlints"
    code=glints(read(base,colour),RINGS)
    if assets.does_asset_exist(ROOT+"/"+name):
        trial=assets.load_asset(ROOT+"/"+name)
        assert read(trial,colour)==code and read(trial,offset)==displacement()
        return trial
    trial=tools.duplicate_asset(name,ROOT,base)
    assert trial and trial!=base
    value=node(trial,colour)
    assert value!=node(base,colour)
    uv=MEL.create_material_expression(trial,u.MaterialExpressionTextureCoordinate)
    MEL.add_custom_input(value,"ChannelUV")
    assert MEL.connect_material_expressions(uv,"",value,"ChannelUV")
    value.set_editor_property("code",code)
    return finish(trial)

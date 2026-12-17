"""Use the viewing angle and underlying water slope to light parts of each crest."""
from CreekRain import drifting, impacts
from Estuary import displacement


def arcs(source):
    source=source.replace("\r","")
    begin="float2 axis = float2(1.,0.);"
    response="sparkle += weight*(.60*crater+dot(band,float2(.46,.39)));"
    if source.count(begin)!=1 or source.count(response)!=1:
        raise ValueError("Review the latest creek surface before isolating highlights")
    # Reuse the undisturbed water surface so earlier rain layers never
    # steer a later strike. Keep the actual two-sided wave normals intact.
    return source.replace(begin, """float2 viewSlope = Parameters.CameraVector.xy+3.5*slope;
    float2 facet = viewSlope*rsqrt(.09+dot(viewSlope,viewSlope));
    float2 axis = float2(1.,0.);""").replace(response,"""// A circular wave can catch light on only part of the crest.
        float facing = dot(radial,facet);
        float rim = .34+.66*saturate(.14+.35*facing+1.12*facing*facing);
        sparkle += weight*(.60*crater+rim*dot(band,float2(.46,.39)));""")


def create():
    import unreal as u
    from CoastMaterials import ROOT,MEL
    from Spindrift import assets,tools,finish
    from Wash import RINGS
    colour=u.MaterialProperty.MP_BASE_COLOR
    offset=u.MaterialProperty.MP_WORLD_POSITION_OFFSET
    specular=u.MaterialProperty.MP_SPECULAR
    node=MEL.get_material_property_input_node
    def read(mat,pin):
        return node(mat,pin).get_editor_property("code").replace("\r","")
    source=assets.load_asset(ROOT+"/M_CreekStorm")
    base=assets.load_asset(ROOT+"/M_CreekDrift")
    assert read(base,offset)==displacement() and node(base,specular)==node(base,colour)
    assert read(base,colour)==drifting(impacts(read(source,colour),RINGS))
    code=arcs(read(base,colour))
    name="M_CreekFacets"
    if assets.does_asset_exist(ROOT+"/"+name):
        trial=assets.load_asset(ROOT+"/"+name)
        assert read(trial,colour)==code and read(trial,offset)==displacement()
        assert node(trial,specular)==node(trial,colour)
        return trial
    trial=tools.duplicate_asset(name,ROOT,base)
    assert trial and trial!=base
    value=node(trial,colour)
    assert value!=node(base,colour) and node(trial,specular)==value
    value.set_editor_property("code",code)
    return finish(trial)

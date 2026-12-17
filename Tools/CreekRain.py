"""Vary trailing waves and optionally carry both crests with signed creek flow."""
from DriftingWake import candidate
from Estuary import displacement, shade
from Glints import glints
from RillMaterial import surface_code
from Storm import storm
from Streamers import streamers


def impacts(source,rings):
    source=source.replace("\r","")
    base=streamers(candidate(shade(surface_code(rings)),rings),rings)
    speed="float2 wave = radius-float2(.036,.002)-age*float2(.242,.158);"
    weight="band.y *= .65*smoothstep(.12,.32,age);"
    if source!=storm(glints(base,rings),rings) or source.count(speed)!=1 or source.count(weight)!=1:
        raise ValueError("Review the edited creek material before changing droplet motion")
    # The impact hash changes only after the previous wave has faded.
    # Fold its position bits together so speed does not track a single axis.
    return source.replace(speed,"""float echoSpeed = .13+.04*float((h^(h>>10u))&255u)/255.;
        float echoGain = .15+.60*float((h>>20u)&255u)/255.;
        float2 wave = radius-float2(.036,.002)-age*float2(.242,echoSpeed);""").replace(
            weight,"band.y *= echoGain*smoothstep(.12,.32,age);")


def drifting(source):
    source=source.replace("\r","")
    old="float2 local = frac(uv)-centre;"
    tick="float tick = t*(1.08+.73*float(salt>>16u)/65536.)+float(salt&65535u)/65536.;"
    if source.count(old)!=1 or source.count(tick)!=1:
        raise ValueError("Check creek rain inputs")
    return source.replace(tick, """float rate = 1.08+.73*float(salt>>16u)/65536.;
        float tick = t*rate+float(salt&65535u)/65536.;""").replace(old,"""// Advect from the original strike, including in reverse currents.
        // Reserve room for the widest outer crest on every grid edge.
        float2 current = float2(dot(flow,axis),dot(flow,tangent));
        float2 travel = current*(.36*(1.-delay)/(rate*cellM*(1.+speed)));
        float2 room = .168-sign(current)*(centre-.5);
        float2 portion = max(room,0.)/max(abs(travel),.00001);
        float carry = min(1.,min(portion.x,portion.y));
        float2 local = frac(uv)-centre-travel*(carry*age);""")


def create(*,drift=False):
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
    base=assets.load_asset(ROOT+"/M_CreekStorm")
    assert read(base,offset)==displacement() and node(base,specular)==node(base,colour)
    code=impacts(read(base,colour),RINGS)
    if drift:
        code=drifting(code)
    name="M_CreekDrift" if drift else "M_CreekRain"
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

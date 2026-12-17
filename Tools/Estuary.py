"""Derive the estuary from the original editable creek without changing it."""
from pathlib import Path
from Swash import motion
from RillMaterial import RISE, surface_code

PACKET="""
// Give each half-cycle a new origin. The layer being replaced has zero
// weight and zero weight derivative at its birth. Neighbours stay coherent.
int birth = 2*(int)floor(t*.71+i*.5)-i;
uint bits = asuint(birth)*0x9e3779b9u+0x85ebca6bu;
bits = (bits^(bits>>16u))*0x7feb352du;
bits = (bits^(bits>>15u))*0x846ca68bu;
bits ^= bits>>16u;
float2 driftSeed = float2(bits&65535u,bits>>16u)*(3./65535.)-1.5;
q += driftSeed;
"""


def shade(code):
    marker="    // Bend neighbouring streaks"
    amount="WhiteWater*flecks*"
    assert code.count(marker)==code.count(amount)==1
    return code.replace(marker,PACKET+marker).replace(amount,amount+"(.41+.59*shear)*")


def displacement():
    path=Path(__file__).resolve().parents[1]/"Source/UnwrittenLands/CoastEstuary.h"
    expr=path.read_text().split("// MOUTH_BEGIN",1)[1].split("// MOUTH_END",1)[0].strip()
    expr=expr.replace("const double ","float ").replace("Ramp(","smoothstep(").replace("Mix(","lerp(")
    expr=expr.replace("return ", "float shift = ")
    return """
float rise=.03*Runoff*saturate(VertexData.b);
[branch] if (BeachUV.x<=-.69) return float3(0.,0.,100.*rise);
float t=ClockSeconds+TimeOffset;
float2 p=PositionCm.xy*.01;
""" + motion() + """
float d=BeachUV.x,z=BeachUV.y;
""" + expr + """
return float3(0.,0.,100.*shift);
"""


def create():
    import unreal as u
    from CoastMaterials import MEL,ROOT
    from Spindrift import assets,tools,finish
    from Wash import RINGS
    name="M_Estuary"
    prop=u.MaterialProperty
    node=lambda m,p:MEL.get_material_property_input_node(m,p)
    read=lambda m,p:node(m,p).get_editor_property("code").replace("\r","")
    base=assets.load_asset(ROOT+"/M_Rill")
    colour,offset=prop.MP_BASE_COLOR,prop.MP_WORLD_POSITION_OFFSET
    assert read(base,colour)==surface_code(RINGS) and read(base,offset)==RISE
    if assets.does_asset_exist(ROOT+"/"+name):
        m=assets.load_asset(ROOT+"/"+name)
        assert read(m,colour)==shade(surface_code(RINGS)) and read(m,offset)==displacement()
        return m
    m=tools.duplicate_asset(name,ROOT,base)
    assert m and m!=base
    node(m,colour).set_editor_property("code",shade(surface_code(RINGS)))
    rise=node(m,offset)
    rise.set_editor_property("description","Shared shoreline wave and creek runoff")
    for pin,kind in (("BeachUV",u.MaterialExpressionTextureCoordinate),
                     ("PositionCm",u.MaterialExpressionWorldPosition),
                     ("ClockSeconds",u.MaterialExpressionTime),
                     ("TimeOffset",None),("SwellGain",None),("SwashReach",None)):
        src=MEL.create_material_expression(m,kind or u.MaterialExpressionScalarParameter)
        if not kind:
            src.set_editor_property("parameter_name",pin)
            src.set_editor_property("group","Creek")
            src.set_editor_property("default_value",0. if pin=="TimeOffset" else 1.)
        MEL.add_custom_input(rise,pin)
        assert MEL.connect_material_expressions(src,"",rise,pin)
    rise.set_editor_property("code",displacement())
    return finish(m)

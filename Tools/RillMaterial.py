"""Editable thin fresh water, driven by the downhill current and server time."""
from hashlib import sha256

RISE = "return float3(0.,0.,3.*Runoff*VertexData.b);"
ORIGINAL = "6863186cdfe3141ca9fed7d2f9d46cd344b17c09da3214f83ca4eebb24111780"


def surface_code(rings):
    return """
float2 p = PositionCm.xy*.01;
float t = ClockSeconds + TimeOffset;
float2 flow = (VertexData.rg-.5)*4.*(1.+.2*Runoff);
float speed = length(flow);
float2 dir = flow / max(.01,speed);
float2 side = float2(-dir.y,dir.x);
float water = saturate(VertexData.b);
float2 wind = WindVelocity.xy;
float footprint = max(length(ddx(p)),length(ddy(p)));
float closeDetail = 1.-smoothstep(.023,.105,footprint);
float2 slope = float2(0.,0.);
float flecks = 0.;
float shear = saturate(Turbulence);
float traces = 0.;
// Advect two overlapping short packets. Reset only when that packet has
// zero weight, so the fast outside bank does not stretch across turns.
[unroll] for (int i=0;i<2;i++)
{
    float phase = frac(t*.71+i*.5);
    float w = .5-.5*cos(6.2831853*phase);
    float2 q = p - (flow*Drift + wind*.003)*(phase-.5)/.71;
    // Bend neighbouring streaks around the shear seam. Keep the long
    // component moving with the signed flow, including the return lane.
    float2 bend = sin(float2(dot(q,float2(5.7,3.4)),dot(q,float2(-4.6,6.2)))
                      + (phase-.5)*float2(2.9,-2.3));
    q += (.019+.091*shear)*bend;
    float a = dot(q,float2(7.2,-12.7))+sin(dot(q,float2(3.3,7.1)));
    float b = dot(q,float2(16.1,7.9))+.74*sin(a*.81);
    float g = sin(a)+.61*cos(b)+.31*sin(1.85*b+.75*a);
    float riffle = sin(dot(q,float2(-25.,23.3))+1.45*g);
    slope += w*(dir*(.47*g+.37*riffle)+side*(.44*cos(a)-.29*sin(b)));
    flecks += w*smoothstep(1.04,1.87,g+.36*riffle);
    // Average three samples along the flow. Opposed offsets reduce to a
    // cosine factor, preserving narrow lanes that run with the current.
    float2 bands = float2(dot(q,float2(19.,-17.)),dot(q,float2(17.,19.)));
    float2 along = float2(dot(dir,float2(19.,-17.)),dot(dir,float2(17.,19.)));
    float crossBand = dot(sin(bands+.81*g),.5+.5*cos(.096*along));
    float lineMask = smoothstep(.52,1.18,crossBand);
    traces += w*lineMask*smoothstep(-.57,.85,g+.39*bend.x);
    slope += w*shear*(side*crossBand+dir*bend.y)*.72;
}
float swift = smoothstep(.45,1.85,speed);
float froth = .26+.44*swift;
float foam = WhiteWater*flecks*(.18+.82*swift)*smoothstep(.07,.42,water);
foam += WhiteWater*traces*(.18*swift+.73*shear)*smoothstep(.025,.25,water);
slope *= Relief*(.042+.072*swift)*(.54+.46*closeDetail);
float rain = saturate(RainIntensity);
float sparkle = 0.;
float drops = sqrt(rain)*smoothstep(.01,.16,water)*(1.-smoothstep(.031,.11,footprint));
[branch] if (drops>.001)
{
    // Three independent rotated grids overlap. A new strike changes the
    // centre, delay and strength only after the previous rings have died.
    float2 axis = float2(1.,0.);
    [unroll] for (uint layer=0u; layer<3u; ++layer)
    {
        float2 tangent = float2(-axis.y,axis.x);
        float cellM = .67+.19*float(layer);
        float2 uv = float2(dot(p,axis),dot(p,tangent))/cellM;
        uint2 cell = asuint((int2)floor(uv));
        uint salt = cell.x*0x8da6b343u ^ cell.y*0xd8163841u ^ ((layer+1u)*0x71c64a31u);
        salt = (salt^(salt>>16u))*0x7feb352du;
        salt ^= salt>>15u;
        float tick = t*(1.08+.73*float(salt>>16u)/65536.)+float(salt&65535u)/65536.;
        uint h = salt ^ (asuint((int)floor(tick))*0x9e3779b9u);
        h = (h^(h>>16u))*0x7feb352du;
        h = (h^(h>>15u))*0x846ca68bu;
        h ^= h>>16u;
        float2 centre = .332+.336*float2(h&1023u,(h>>10u)&1023u)/1023.;
        float delay = .16*float(h>>28u)/15.;
        float age = saturate((frac(tick)-delay)/(1.-delay));
        float power = .61+.39*float((h>>20u)&255u)/255.;
        float life = smoothstep(0.,.064,age)*(1.-smoothstep(.39,.97,age));
        float2 local = frac(uv)-centre;
        float radius = sqrt(dot(local,local)+.000009);
        float2 radial = (axis*local.x+tangent*local.y)/radius;
        float2 wave = radius-float2(.036,.002)-age*float2(.242,.158);
        // Widen a little at eye height. Max extent .036+.242*.97+.057
        // stays inside the minimum centre margin of .332 cell widths.
        float width = clamp(.022+.54*footprint/cellM,.022,.057);
        float2 band = 1.-smoothstep(.15*width,width,abs(wave));
        band.y *= .65*smoothstep(.12,.32,age);
        float kick = dot(band,wave/width)*3.8;
        float crater = (1.-smoothstep(.05,.24,age))*(1.-smoothstep(.01,.071,radius));
        float weight = life*drops*power;
        slope += radial*(.30*kick+.39*crater)*weight;
        sparkle += weight*(.60*crater+dot(band,float2(.46,.39)));
        axis = .8*axis+.6*tangent;
    }
}
""" + rings + """
float3 normal = cross(ddy(PositionCm),ddx(PositionCm));
normal *= normal.z<0. ? -1. : 1.;
normal = normal / max(length(normal),.00001);
SurfaceNormal = normalize(float3(normal.xy-slope,max(normal.z,.25)));
sparkle = saturate(sparkle);
SurfaceRough = saturate(.115+.053*swift+.34*foam+.061*rain-.093*sparkle);
SurfaceOpacity = saturate(.10+.13*water+foam*.71+.31*sparkle);
return lerp(float3(.023,.081,.083),float3(.72,.79,.76),saturate(foam+.56*sparkle));
"""


def needs_update(existing, target, rise):
    existing = existing.replace("\r\n", "\n")
    if rise != RISE:
        raise RuntimeError("Review modified channel rise")
    if existing == target:
        return False
    if sha256(existing.encode()).hexdigest() != ORIGINAL:
        raise RuntimeError("Refusing to overwrite edited M_Rill surface")
    return True


def create():
    import unreal as u
    from CoastMaterials import MEL, ROOT
    from Spindrift import assets, tools, finish
    from Optics import VOLUME
    from Wash import RINGS

    code = surface_code(RINGS)
    prop = u.MaterialProperty
    def turbulence(node, vertex):
        MEL.add_custom_input(node,"Turbulence")
        if not MEL.connect_material_expressions(vertex,"A",node,"Turbulence"):
            raise RuntimeError("Cannot wire M_Rill turbulence")
        node.set_editor_property("code",code)

    name="M_Rill"
    path=ROOT+"/"+name
    if assets.does_asset_exist(path):
        current=assets.load_asset(path)
        if not isinstance(current,u.Material) or current.get_editor_property("shading_model")!=u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER:
            raise RuntimeError("Unexpected M_Rill asset")
        shade=MEL.get_material_property_input_node(current,prop.MP_BASE_COLOR)
        rise=MEL.get_material_property_input_node(current,prop.MP_WORLD_POSITION_OFFSET)
        if not all(isinstance(n,u.MaterialExpressionCustom) for n in (shade,rise)):
            raise RuntimeError("Review changed M_Rill graph")
        if not needs_update(shade.get_editor_property("code"),code,rise.get_editor_property("code")):
            return current
        if "Turbulence" in MEL.get_material_expression_input_names(shade):
            raise RuntimeError("Unexpected turbulence pin on prior M_Rill")
        vertex=MEL.create_material_expression(current,u.MaterialExpressionVertexColor)
        turbulence(shade,vertex)
        errors=MEL.recompile_material(current)
        if errors or not assets.save_loaded_asset(current,False):
            raise RuntimeError(f"Cannot update M_Rill: {errors}")
        return current
    m=tools.create_asset(name,ROOT,u.Material,u.MaterialFactoryNew())
    assert m
    m.set_editor_property("tangent_space_normal",False)
    def parameter(key,value):
        vector=isinstance(value,tuple)
        kind=u.MaterialExpressionVectorParameter if vector else u.MaterialExpressionScalarParameter
        node=MEL.create_material_expression(m,kind)
        node.set_editor_property("parameter_name",key)
        node.set_editor_property("group","Creek")
        node.set_editor_property("default_value",u.LinearColor(*value,1.) if vector else value)
        return node
    shade=MEL.create_material_expression(m,u.MaterialExpressionCustom)
    shade.set_editor_property("description","Current, standing ripples and footsteps")
    params=dict(TimeOffset=0.,Drift=1.,Relief=1.,WhiteWater=.76,WakeGain=.67,
                WindVelocity=(1.,0.,0.),RainIntensity=0.,Runoff=0.)
    params.update({"Wake"+letter:(0.,0.,-10.) for letter in "ABCD"})
    sources={key:parameter(key,value) for key,value in params.items()}
    for key,kind in (("PositionCm",u.MaterialExpressionWorldPosition),
                     ("VertexData",u.MaterialExpressionVertexColor),("ClockSeconds",u.MaterialExpressionTime)):
        sources[key]=MEL.create_material_expression(m,kind)
    for key,source in sources.items():
        MEL.add_custom_input(shade,key)
        assert MEL.connect_material_expressions(source,"",shade,key)
    turbulence(shade,sources["VertexData"])
    assert MEL.connect_material_property(shade,"",prop.MP_BASE_COLOR)
    for pin,kind,output in (("SurfaceNormal",u.CustomMaterialOutputType.CMOT_FLOAT3,prop.MP_NORMAL),
                            ("SurfaceRough",u.CustomMaterialOutputType.CMOT_FLOAT1,prop.MP_ROUGHNESS),
                            ("SurfaceOpacity",u.CustomMaterialOutputType.CMOT_FLOAT1,prop.MP_OPACITY)):
        MEL.add_custom_output(shade,pin,kind)
        assert MEL.connect_material_property(shade,pin,output)
    assert MEL.connect_material_property(parameter("WaterSpecular",.21),"",prop.MP_SPECULAR)
    rise=MEL.create_material_expression(m,u.MaterialExpressionCustom)
    rise.set_editor_property("description","Raise the channel centre up to three centimetres")
    rise.set_editor_property("code",RISE)
    for pin in ("Runoff","VertexData"):
        MEL.add_custom_input(rise,pin)
        assert MEL.connect_material_expressions(sources[pin],"",rise,pin)
    assert MEL.connect_material_property(rise,"",prop.MP_WORLD_POSITION_OFFSET)
    volume=[parameter(key,value) for key,value in VOLUME]
    out=MEL.create_material_expression(m,u.MaterialExpressionSingleLayerWaterMaterialOutput)
    pins=MEL.get_material_expression_input_names(out)
    assert len(pins)==len(volume)
    for source,pin in zip(volume,pins):
        assert MEL.connect_material_expressions(source,"",out,pin)
    m.set_editor_property("shading_model",u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
    return finish(m)

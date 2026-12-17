"""Author a new Single Layer Water master and instance for passing showers."""


# Position and clock come from WildSea, in metres and server seconds. Keep
# the footprint outside pixel-dependent branches. Distant rain and strong
# chop lose the fine rings first, then the added roughness.
IMPACTS = """
float rainRough = 0.;
float2 rainFoot = fwidth(p);
[branch] if (RainIntensity > 0.)
{
    float rainRange = length(PositionCm.xyz - RainEyeCm.xyz)*.01;
    float rainFall = saturate(RainIntensity)*(1.-smoothstep(6.,15.,rainRange));
    rainFall *= smoothstep(0.,.08,depthM)*(1.-.63*smoothstep(.25,1.65,force));
    rainRough = .043*rainFall;
    float footprintM = max(rainFoot.x,rainFoot.y);
    [branch] if (rainFall > .0001 && footprintM < .045)
    {
        // Two differently oriented grids. Each cell gets an independent
        // cadence and a fresh centre, strength and delay for every strike.
        float2 aUV = p/.56;
        float2 bUV = float2(.8*p.x+.6*p.y,.8*p.y-.6*p.x)/.79;
        uint2 ix = asuint((int2)floor(float2(aUV.x,bUV.x)));
        uint2 iy = asuint((int2)floor(float2(aUV.y,bUV.y)));
        uint2 salt = ix*0x8da6b343u ^ iy*0xd8163841u ^ uint2(0x71c64a31u,0x239b8705u);
        salt = (salt^(salt>>16u))*0x7feb352du;
        salt ^= salt>>15u;
        float2 tempo = float2(1.62,1.19) + .68*float2(salt>>16u)/65536.;
        float2 tick = t*tempo + float2(salt&65535u)/65536.;
        uint2 h = salt ^ (asuint((int2)floor(tick))*0x9e3779b9u);
        h = (h^(h>>16u))*0x7feb352du;
        h = (h^(h>>15u))*0x846ca68bu;
        h ^= h>>16u;
        float2 delay = .16*float2(h>>28u)/15.;
        float2 age = saturate((frac(tick)-delay)/(1.-delay));
        float2 power = .57+.43*float2((h>>20u)&255u)/255.;
        float2 qx = frac(float2(aUV.x,bUV.x))-.315-.37*float2(h&1023u)/1023.;
        float2 qy = frac(float2(aUV.y,bUV.y))-.315-.37*float2((h>>10u)&1023u)/1023.;

        // Each ring fades to zero before its edge reaches the cell boundary
        // or its centre changes. Filter by the actual world-space footprint.
        float2 radius = sqrt(qx*qx+qy*qy+.000004);
        float2 wave = radius-(.042+.19*age);
        float2 life = smoothstep(0.,.105,age)*(1.-smoothstep(.20,.91,age));
        float2 visible = 1.-smoothstep(.014,.056,footprintM/float2(.56,.79));
        float2 band = 1.-smoothstep(.014,.092,abs(wave));
        float2 kick = sin(55.*wave)*band*life*visible*power/radius;
        float2 first = float2(qx.x,qy.x)*kick.x;
        float2 second = float2(.8*qx.y-.6*qy.y,.6*qx.y+.8*qy.y)*kick.y;
        slope += (first+second)*(.108*rainFall);
    }
}
"""


def transform(code):
    """Modify the final slope and roughness only. Preserve foam and wakes."""
    code = code.replace("\r\n", "\n")
    normal = "SurfaceNormal = normalize(float3(-slope"
    final = "return saturate(lerp(sea"
    anchors = ("foam=saturate(foam+disturbance*WakeGain);", normal,
               "SurfaceRough = lerp(SurfaceRough, saturate(facetRough), detail);", final)
    if any(code.count(key) != 1 for key in anchors) or "RainIntensity" in code:
        raise RuntimeError("Review edited WildSea surface before adding rain")
    if not (code.index(anchors[0]) < code.index(normal) < code.index(anchors[2]) < code.index(final)):
        raise RuntimeError("Unexpected order of WildSea outputs")
    code = code.replace(normal, IMPACTS + normal)
    return code.replace(final, "SurfaceRough = saturate(SurfaceRough + rainRough);\n" + final)


def create_rain_sea():
    """Return MI_RainSea. Set RainIntensity on the local water MID in [0,1]."""
    import unreal as ue
    from CoastMaterials import MEL, ROOT
    from Spindrift import assets, tools, finish

    def load(name, kind):
        item = assets.load_asset(ROOT + "/" + name)
        if not isinstance(item, kind):
            raise RuntimeError("Missing or unexpected asset " + name)
        return item

    name = "MI_RainSea"
    if assets.does_asset_exist(ROOT + "/" + name):
        return load(name, ue.MaterialInstanceConstant)
    original = load("MI_WildSea", ue.MaterialInstanceConstant)
    master_name = "M_RainSea"
    if assets.does_asset_exist(ROOT + "/" + master_name):
        master = load(master_name, ue.Material)
    else:
        source = load("M_WildSea", ue.Material)
        prop = ue.MaterialProperty.MP_BASE_COLOR
        old = MEL.get_material_property_input_node(source, prop)
        if not isinstance(old, ue.MaterialExpressionCustom):
            raise RuntimeError("Expected the custom WildSea surface")
        code = transform(old.get_editor_property("code"))
        master = tools.duplicate_asset(master_name, ROOT, source)
        if not master or master == source:
            raise RuntimeError("Cannot duplicate M_WildSea")
        surface = MEL.get_material_property_input_node(master, prop)
        if not surface or surface == old:
            raise RuntimeError("Expected an independent water graph")
        intensity = MEL.create_material_expression(master, ue.MaterialExpressionScalarParameter)
        intensity.set_editor_property("parameter_name", "RainIntensity")
        intensity.set_editor_property("group", "Weather")
        intensity.set_editor_property("default_value", 0.)
        eye = MEL.create_material_expression(master, ue.MaterialExpressionCameraPositionWS)
        for key, node in (("RainIntensity", intensity), ("RainEyeCm", eye)):
            MEL.add_custom_input(surface, key)
            if not MEL.connect_material_expressions(node, "", surface, key):
                raise RuntimeError("Cannot connect " + key)
        surface.set_editor_property("code", code)
        finish(master)
    instance = tools.duplicate_asset(name, ROOT, original)
    if not instance or instance == original:
        raise RuntimeError("Cannot duplicate MI_WildSea")
    MEL.set_material_instance_parent(instance, master)
    MEL.update_material_instance(instance)
    if not assets.save_loaded_asset(instance, False):
        raise RuntimeError("Cannot save " + name)
    return instance

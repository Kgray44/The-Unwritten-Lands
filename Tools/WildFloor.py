"""Derive a native coastal floor without changing the RainGround assets."""


FLOOR = """
// Four triangular fields, each rotated away from the previous one. Smooth
// radial weights avoid the straight seams of the square value-noise grid.
float2 uv = p.xy + p.z*float2(.14,-.19);
float2 dxFloor = ddx(uv), dyFloor = ddy(uv);
float footprint = max(length(dxFloor),length(dyFloor));
float4 field = 0.;
float2 slope = 0.;
float2 axis = float2(.8,.6);
float frequency = .214;
[unroll] for (int i=0; i<4; ++i)
{
    float2 side = float2(-axis.y,axis.x);
    float2 q = float2(dot(uv,axis),dot(uv,side))*frequency;
    float2 skew = float2(q.x-.57735027*q.y,1.15470054*q.y);
    float2 f = frac(skew);
    float top = step(1.,f.x+f.y);
    float3 ex = float3(top,1.,0.);
    float3 ey = float3(top,0.,1.);
    float3 x = f.x-ex+.5*(f.y-ey);
    float3 y = .8660254*(f.y-ey);
    float3 w = max(0.,.75-x*x-y*y);
    float3 weight = w*w*w;
    float inv = rcp(dot(weight,float3(1.,1.,1.)));
    uint2 cell = asuint((int2)floor(skew));
    uint3 bits = ((cell.x+(uint3)ex)*0x8da6b343u) ^ ((cell.y+(uint3)ey)*0xd8163841u);
    bits ^= (uint)(i+1)*0x9e3779b9u;
    bits = (bits^(bits>>16u))*0x7feb352du;
    bits ^= bits>>15u;
    float3 h = float3(bits>>8u)*(1./16777216.)-.5;
    float z = dot(h,weight)*inv;
    float3 rise = (-6.*inv)*w*w*(h-z);
    float visible = 1.-smoothstep(.24,.84,footprint*frequency);
    field[i] = z*visible;
    slope += (axis*dot(x,rise)+side*dot(y,rise))*visible*(.11+.136*i);
    frequency *= 4.57;
    axis = float2(.28*axis.x-.96*axis.y,.96*axis.x+.28*axis.y);
}

// The island supplies slope and moisture through the terrain vertex colors.
// Let each material expose a different layer at the same erosion boundary.
float strength = saturate(DetailStrength);
float grain = dot(field,float4(.19,.32,.39,.37))*GrainContrast;
float soilBand = dot(field,float4(.65,.45,.28,.16));
float stone = 1.-smoothstep(.017,.063,VertexData.g-VertexData.b);
float damp = 1.-smoothstep(.13,.98,heightM+.64*grain);
float turf = (1.-stone)*smoothstep(1.38,3.86,heightM+1.75*soilBand);
float green = saturate((.215-VertexData.r)*5.5+.39*field.x);
float cover = smoothstep(-.21,.23,soilBand+.24*green);
float sod = smoothstep(-.11,.115,.57*soilBand+.47*field.z+.27*field.w+.07);
float humus = turf*(1.-sod)*strength*saturate(SoilExposure)*(.94-.27*cover);
float ridge = saturate(1.-abs(3.6*field.z+1.23*field.w));
float3 moss = lerp(float3(.138,.134,.049),float3(.028,.075,.021),green);
float3 sward = moss*lerp(float3(1.20,.94,.76),float3(.66,1.12,.80),cover);
float3 earth = lerp(float3(.044,.026,.014),float3(.156,.098,.043),saturate(.48+field.y));
float3 rock = lerp(float3(.057,.060,.056),float3(.185,.167,.145),saturate(.5+soilBand));
float3 sand = lerp(float3(.207,.163,.101),float3(.377,.297,.187),saturate(.54+soilBand));
float3 base = lerp(VertexData.rgb,lerp(sand,rock,stone),strength*(1.-turf));
base = lerp(base,sward,turf*strength);
base = lerp(base,earth,humus);
float rough = DryRoughness-.43*damp-.12*stone-.055*humus+.14*grain;
float relief = 1.+strength*(.24*turf+.39*stone+.30*ridge-.21*damp);
float shade = clamp(1.+grain*(.86+.61*turf)-.14*ridge*strength,.50,1.57)*(1.-.44*damp);
shade *= 1.-.16*humus-.10*stone*ridge;

// Two independent scatters at 39 and 14 cm. Long curled blades, chipped
// stone edges and contact shadows share the filtered analytic profiles.
// Derivatives above keep the optional work coherent near grazing angles.
float loose = strength*saturate(LooseCover);
[branch] if (footprint<.035 && loose>0.)
{
    [unroll] for (int j=0; j<2; ++j)
    {
        float fade = 1.-smoothstep(.017,.035,footprint*(1.+1.5*j));
        [branch] if (j>0 && fade<=0.) break;
        float2 frame = j==0 ? float2(.92,-.392) : float2(.384,.923);
        float rate = j==0 ? 2.57 : 7.13;
        float2 side = float2(-frame.y,frame.x);
        float2 grid = float2(dot(uv,frame),dot(uv,side))*rate;
        uint2 cell = asuint((int2)floor(grid));
        uint key = (cell.x*0x8da6b343u)^(cell.y*0xd8163841u)^0x79ab9badu;
        key = (key^(key>>16u))*0x7feb352du;
        key = (key^(key>>15u))*0x846ca68bu;
        key ^= key>>16u;
        float4 h = float4((key>>uint4(0,8,16,24))&255u)/255.;
        float2 along = normalize(float2(h.x,h.y)*2.-1.);
        float2 across = float2(-along.y,along.x);
        float blade = smoothstep(.36,.66,turf)*step(.24,h.z);
        float2 halfSize = lerp(float2(.136,.105),float2(.224,.038),blade);
        halfSize *= .58+.49*h.w;
        float2 offset = frac(grid)-.5+(.54-.40*blade)*(h.zw-.5);
        float2 loc = float2(dot(offset,along),dot(offset,across))/halfSize;
        loc.y += blade*(.87*loc.x*loc.x-.32);
        float d2 = dot(loc,loc)+blade*.47*loc.x;
        float shape = 1.-smoothstep(.44,1.12,d2+field.w*.47*(1.-blade));
        float2 bladeAxis = frame*across.x+side*across.y;
        float widthPx = rate*max(abs(dot(dxFloor,bladeAxis)),abs(dot(dyFloor,bladeAxis)));
        float visibility = 1.-smoothstep(.44,1.39,widthPx/halfSize.y);
        float scatter = smoothstep(-.12,.17,h.z-.46+.86*soilBand+.24*j+.11*stone);
        float mask = loose*visibility*scatter*fade;
        float mark = shape*mask;
        float3 pebble = lerp(float3(.045,.042,.037),float3(.292,.252,.193),h.w);
        float3 sprig = lerp(float3(.056,.085,.021),float3(.309,.205,.070),h.x);
        base = lerp(base,lerp(pebble,sprig,blade),mark);
        shade *= 1.-.34*mask*(1.-shape)*(1.-smoothstep(.75,2.12,d2));
        float2 down = along*(loc.x*halfSize.y/halfSize.x)+across*loc.y;
        slope -= mark*(3.6-1.17*blade)*(frame*down.x+side*down.y);
        rough -= mark*(.14-.065*blade);
    }
}
"""


def transform(code):
    """Preserve world units, the existing rain response and output contract."""
    code = code.replace("\r\n", "\n")
    start = "float2 uv = p.xy"
    end = "// Share the original filtered grain fields."
    anchors = ("float heightM =", start, "// Jittered ellipses", end,
               "float reservoir = saturate(GroundWetness);", "SurfaceNormal = normalize(",
               "SurfaceRough = clamp(", "return saturate(base * GroundTint.rgb * shade);")
    if any(code.count(token) != 1 for token in anchors):
        raise RuntimeError("Review changed RainGround shader before deriving WildFloor")
    offsets = [code.index(token) for token in anchors]
    if offsets != sorted(offsets):
        raise RuntimeError("Unexpected order of RainGround expressions")
    return code[:code.index(start)] + FLOOR + code[code.index(end):]


def create_wild_floor():
    """Return an editable MI_WildFloor and never overwrite an existing asset."""
    import unreal as ue
    from CoastMaterials import MEL, ROOT

    assets = ue.EditorAssetLibrary
    tools = ue.AssetToolsHelpers.get_asset_tools()
    prop = ue.MaterialProperty.MP_BASE_COLOR
    source = assets.load_asset(ROOT + "/M_RainGround")
    original = assets.load_asset(ROOT + "/MI_RainGround")
    if (not isinstance(source, ue.Material) or not isinstance(original, ue.MaterialInstanceConstant)
            or original.get_editor_property("parent") != source):
        raise RuntimeError("Inspect the source RainGround material and instance")
    name = "M_WildFloor"
    path = ROOT + "/" + name
    if assets.does_asset_exist(path):
        master = assets.load_asset(path)
        if not isinstance(master, ue.Material):
            raise RuntimeError("Occupied " + path)
    else:
        old = MEL.get_material_property_input_node(source, prop)
        if not isinstance(old, ue.MaterialExpressionCustom):
            raise RuntimeError("Expected a custom RainGround surface")
        code = transform(old.get_editor_property("code"))
        master = tools.duplicate_asset(name, ROOT, source)
        if not master or master == source:
            raise RuntimeError("Could not duplicate RainGround")
        surface = MEL.get_material_property_input_node(master, prop)
        if not surface or surface == old:
            raise RuntimeError("Expected an independent WildFloor expression")
        surface.set_editor_property("code", code)
        errors = MEL.recompile_material(master)
        if errors or not assets.save_loaded_asset(master, False):
            raise RuntimeError(f"Compile or save failed for {path}: {errors}")
    name = "MI_WildFloor"
    path = ROOT + "/" + name
    if assets.does_asset_exist(path):
        instance = assets.load_asset(path)
        if not isinstance(instance, ue.MaterialInstanceConstant) or instance.get_editor_property("parent") != master:
            raise RuntimeError("Occupied " + path)
        return instance
    instance = tools.duplicate_asset(name, ROOT, original)
    if not instance or instance == original:
        raise RuntimeError("Could not duplicate MI_RainGround")
    MEL.set_material_instance_parent(instance, master)
    for key, value in (("DetailStrength", .88), ("LooseCover", .96), ("SoilExposure", .86),
                       ("GrainContrast", .95), ("GrainRelief", .205)):
        if not MEL.set_material_instance_scalar_parameter_value(instance, key, value):
            raise RuntimeError("Missing " + key)
    if not MEL.set_material_instance_vector_parameter_value(
            instance, "GroundTint", ue.LinearColor(.86, .91, .84, 1.)):
        raise RuntimeError("Missing GroundTint")
    MEL.update_material_instance(instance)
    if not assets.save_loaded_asset(instance, False):
        raise RuntimeError("Cannot save " + path)
    return instance

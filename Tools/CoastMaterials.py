"""Optional UE 5.9 editor setup for the two native coast master materials.

Run create_materials() with rendering enabled. Existing assets are read only.
Use normal material instances for art direction. The game needs no Python.
"""
import unreal as ue


ROOT = "/Game/UnwrittenLands/Environment"
MEL = ue.MaterialEditingLibrary


# World-anchored value noise. The analytic XY derivative gives the tangent-space
# micro-normal for the heightfield with its U tangent along world X.
TERRAIN = """
float3 p = PositionCm.xyz * 0.01;
float2 uv = p.xy + p.z * float2(0.27, -0.41);
float2 slope = 0;
float variation = 0;
float span = 9.7;
float weight = 0.29;
[unroll] for (int layer = 0; layer < 4; ++layer)
{
    float2 coord = uv / span;
    float2 grid = floor(coord);
    float2 f = frac(coord);
    float2 a = f*f*(3.0 - 2.0*f);
    float2 da = 6.0*f*(1.0 - f);
    float2 footprint = fwidth(coord);
    float keep = 1.0 - smoothstep(0.22, 0.86, max(footprint.x, footprint.y));
    float4 x = grid.x + float4(0,1,0,1);
    float4 y = grid.y + float4(0,0,1,1);
    float4 h = frac(frac(x*0.06711056 + y*0.00583715)*52.982);
    h = frac((h + 0.37)*h*17.43);
    float2 rows = lerp(h.xz, h.yw, a.x);
    variation += keep * weight * (lerp(rows.x, rows.y, a.y) - 0.5);
    float dx = lerp(h.y-h.x, h.w-h.z, a.y);
    slope += keep * da * float2(dx, rows.y - rows.x) * (0.18 + layer*0.22);
    span *= 0.145;
    weight *= 0.90;
}
float damp = 1.0 - smoothstep(0.04, 0.87, p.z - SeaLevelCm*0.01 + variation*0.44);
SurfaceNormal = normalize(float3(-slope * GrainRelief, 1.0));
SurfaceRough = saturate(DryRoughness - damp*0.39 + 0.14*variation);
return saturate(VertexData.rgb * GroundTint.rgb * (1.0 + variation*GrainContrast) * (1.0 - 0.36*damp));
"""


# An opaque W0 surface. Long swell survives calm conditions. Crosswind
# wavelets respond to the local exposure and a gust without changing phase.
# No displacement, collision or gameplay wave height is implied.
OCEAN = """
float2 p = PositionCm.xy * 0.01;
float seconds = ClockSeconds + TimeOffset;
float depthM = saturate(VertexData.r)*8.0;
float exposure = saturate(VertexData.g);
float speed = length(WindVelocity.xy);
float2 dir = speed > 0.001 ? WindVelocity.xy/max(speed, 0.001) : float2(1,0);
float2 across = float2(-dir.y, dir.x);
float2 uv = float2(dot(p, dir), dot(p, across));
float force = saturate(speed * exposure * (1.0 + saturate(GustStrength)) / 11.0);
float2 pixelM = fwidth(uv);
float lod = max(pixelM.x, pixelM.y);
float swell = dot(p, float2(0.36,0.19)) - 1.99*seconds;
float crossSea = dot(p, float2(0.73,-0.39)) - 2.85*seconds;
float2 slope = float2(0.056,0.029)*cos(swell) + float2(0.034,-0.018)*cos(crossSea);
float bend = sin(swell)*0.77 + sin(crossSea)*0.48;
float4 rates = float4(2.32, 6.25, 17.37, 49.15);
float4 spread = float4(0.36, -0.51, 0.13, -0.31);
float4 phase = rates*(uv.x + uv.y*spread) + bend - float4(4.92, 8.31, 13.09, 22.6)*seconds;
float4 aa = saturate(1.0 - lod*rates*0.52);
float4 chop = cos(phase)*aa*float4(0.084, 0.064, 0.054, 0.042)*force;
slope += dir*dot(chop, float4(1,1,1,1)) + across*dot(chop, spread);
slope *= (1.0 - smoothstep(0.4, 4.5, lod))*WaveRelief;
SurfaceNormal = normalize(float3(-slope, 1));
float waterline = max(0.01, FoamReachM)*(0.73 + 0.21*sin(swell) + 0.12*sin(phase.x)*aa.x);
float foam = (1.0 - smoothstep(waterline*0.16, waterline, depthM)) * saturate(FoamStrength);
foam *= 0.62 + 0.20*sin(phase.y)*aa.y + 0.16*sin(phase.z + bend)*aa.z;
SurfaceRough = saturate(WaterRoughness + 0.09*force + 0.32*foam);
float3 sea = lerp(Shallows.rgb, DeepWater.rgb, 1.0-exp(-depthM*0.52));
return saturate(lerp(sea, FoamTint.rgb, foam));
"""


def _create(name, code, parameters, ocean=False, displacement=None):
    path = ROOT + "/" + name
    if ue.EditorAssetLibrary.does_asset_exist(path):
        existing = ue.EditorAssetLibrary.load_asset(path)
        if not isinstance(existing, ue.MaterialInterface):
            raise RuntimeError(f"Occupied material path {path}")
        ue.log(f"Preserved {path}")
        return existing

    material = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        name, ROOT, ue.Material, ue.MaterialFactoryNew())
    if not material:
        raise RuntimeError(f"Could not create {path}")
    if ocean:
        material.set_editor_property("tangent_space_normal", False)

    def node(kind, x, y, **props):
        cls = getattr(ue, "MaterialExpression" + kind)
        expression = MEL.create_material_expression(material, cls, x, y)
        if not expression:
            raise RuntimeError(f"Cannot add {kind} to {path}")
        for key, value in props.items():
            expression.set_editor_property(key, value)
        return expression

    sources = {
        "PositionCm": node("WorldPosition", -980, -450),
        "VertexData": node("VertexColor", -980, -240),
    }
    if ocean:
        sources["ClockSeconds"] = node("Time", -980, -30)
    if displacement:
        sources["PositionCm"].set_editor_property("world_position_shader_offset",
            ue.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    for index, (key, default) in enumerate(parameters.items()):
        vector = isinstance(default, tuple)
        sources[key] = node(
            "VectorParameter" if vector else "ScalarParameter", -980, 170+index*230,
            parameter_name=key,
            default_value=ue.LinearColor(*default, 1.0) if vector else default,
            group="Weather" if key in ("WindVelocity", "GustStrength", "TimeOffset") else name[2:])

    custom = node("Custom", -475, 0, description=name[2:] + " surface", code=code)
    for pin, source in sources.items():
        MEL.add_custom_input(custom, pin)
        if not MEL.connect_material_expressions(source, "", custom, pin):
            raise RuntimeError(f"Unconnected {path} input {pin}")
    MEL.add_custom_output(custom, "SurfaceNormal", ue.CustomMaterialOutputType.CMOT_FLOAT3)
    MEL.add_custom_output(custom, "SurfaceRough", ue.CustomMaterialOutputType.CMOT_FLOAT1)
    for pin, prop in (("", ue.MaterialProperty.MP_BASE_COLOR),
                      ("SurfaceNormal", ue.MaterialProperty.MP_NORMAL),
                      ("SurfaceRough", ue.MaterialProperty.MP_ROUGHNESS)):
        if not MEL.connect_material_property(custom, pin, prop):
            raise RuntimeError(f"Unconnected {path} property {prop}")
    if displacement:
        motion = node("Custom", -475, -680, description="Long wave displacement in cm", code=displacement)
        for pin in ("PositionCm", "VertexData", "ClockSeconds", "TimeOffset", "SwellGain", "Choppiness"):
            MEL.add_custom_input(motion, pin)
            if not MEL.connect_material_expressions(sources[pin], "", motion, pin):
                raise RuntimeError("Displacement input " + pin)
        if not MEL.connect_material_property(motion, "", ue.MaterialProperty.MP_WORLD_POSITION_OFFSET):
            raise RuntimeError("Displacement output")
    MEL.layout_material_expressions(material)
    errors = MEL.recompile_material(material)
    if errors:
        raise RuntimeError(f"Compile failed for {path}: {list(errors)}")
    if not ue.EditorAssetLibrary.save_loaded_asset(material, False):
        raise RuntimeError(f"Save failed for {path}")
    ue.log(f"Created {path}")
    return material


def create_materials():
    """Return terrain and ocean. Supply linear vertex colors on both meshes.

    Terrain RGB gives albedo. Ocean R encodes water depth / 8 m, G is
    wind exposure. A white ocean vertex represents exposed deep water.
    WindVelocity.xy points downwind in m/s. TimeOffset is server minus local
    game time in seconds. GustStrength is a normalized weather input.
    """
    terrain = _create("M_Terrain", TERRAIN, {
        "GroundTint": (1.0, 1.0, 1.0), "SeaLevelCm": 0.0,
        "DryRoughness": 0.84, "GrainContrast": 1.0, "GrainRelief": 0.22,
    })
    ocean = _create("M_Ocean", OCEAN, {
        "WindVelocity": (5.0, 2.0, 0.0), "GustStrength": 0.0, "TimeOffset": 0.0,
        "Shallows": (0.038, 0.224, 0.202), "DeepWater": (0.006, 0.036, 0.065),
        "FoamTint": (0.72, 0.83, 0.81), "FoamReachM": 0.56, "FoamStrength": 0.87,
        "WaterRoughness": 0.105, "WaveRelief": 1.0,
    }, ocean=True)
    return terrain, ocean

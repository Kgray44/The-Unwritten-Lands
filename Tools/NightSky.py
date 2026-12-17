"""Author a native masked sky material once, without modifying existing assets."""
import unreal as ue

from CoastMaterials import MEL, ROOT


# Keep the depth pass independent of the surface detail. Zero gain also
# removes written depth, so a dark disk cannot obscure the daytime sky.
MASK = """
float2 q = Tex*2.0-1.0;
bool moon = Lunar > .5;
float gain = moon ? MoonLight : StarLight*max(Tint.r,max(Tint.g,Tint.b));
return (gain > .00001 && dot(q,q) < (moon ? .9216 : .81)) ? 1.0 : 0.0;
"""

LIGHT = """
float2 q = Tex*2.0-1.0;
float pixel = max(fwidth(q.x),fwidth(q.y));
float3 result = 0.;
[branch] if (Lunar < .5)
{
    // Slightly broaden the core of very small disks under subpixel jitter.
    float r2 = dot(q,q);
    float core = exp2(-r2*lerp(7.8,4.6,smoothstep(.25,.83,pixel)));
    result = StarLight*Tint.rgb*(.89*core + .11*saturate(1.-r2));
}
else
{
    // A fixed, original lunar near side. The quad's top edge is north.
    float2 p = q/.96;
    float z = sqrt(saturate(1.-dot(p,p)));
    float3 n = float3(p,z);
    float3 sunward = float3(.644,-.237,.727);
    float mu = dot(n,sunward);
    float lit = smoothstep(-.018,.075+pixel,mu);
    float2 ground = p*(1.+.28*(1.-z));

    // Three filtered scales of rock relief, locked to the disk. Warp the
    // basin edges with the two broadest layers and retire subpixel grains.
    float3 rock = 0.;
    float2 cellUV = ground*4.7 + float2(5.23,6.41);
    float freq = 4.7;
    [unroll] for (int i=0;i<3;++i)
    {
        int2 cell = (int2)floor(cellUV);
        uint4 x = asuint(cell.x)+uint4(0,1,0,1);
        uint4 y = asuint(cell.y)+uint4(0,0,1,1);
        uint4 h = x*0x8da6b343u ^ y*0xd8163841u;
        h = (h^(h>>16u))*0x7feb352du;
        h = (h^(h>>15u))*0x846ca68bu;
        float4 v = float4((h^(h>>16u))>>8u)*(1./8388608.)-1.;
        float2 w = smoothstep(0.,1.,frac(cellUV));
        float2 row = lerp(v.xz,v.yw,w.x);
        rock[i] = lerp(row.x,row.y,w.y)*(1.-smoothstep(.4,1.3,pixel*freq));
        cellUV = float2(cellUV.x*.8-cellUV.y*.6,cellUV.x*.6+cellUV.y*.8)*2.38;
        freq *= 2.38;
    }
    float2 b = ground + .095*rock.xy + .046*rock.yz;
    float4 bx = (b.x-float4(-.27,.27,.42,-.52))*float4(2.5,3.4,4.4,4.9);
    float4 by = (b.y-float4(-.29,-.12,.17,.12))*float4(3.1,4.,6.1,3.7);
    float4 basin = bx*bx+by*by;
    float2 pairs = min(basin.xy,basin.zw);
    float maria = 1.-smoothstep(.60,1.21,min(pairs.x,pairs.y)+.31*rock.z);
    float stone = .88 + dot(rock,float3(.13,.11,.085)) - .37*maria;

    // Irregular impact bowls with darker floors and brighter ejecta.
    float4 radius = float4(.138,.077,.094,.061);
    float4 dx = ground.x-float4(.085,.522,-.232,.682);
    float4 dy = ground.y-float4(.511,-.425,.264,-.014);
    float4 d = sqrt(dx*dx+dy*dy)/radius + .085*rock.y;
    float4 aa = min(.7,pixel/radius);
    float4 rim = 1.-smoothstep(.06,.30+aa,abs(d-1.));
    float4 floorShade = 1.-smoothstep(.44,.93+aa,d);
    float4 keep = 1.-smoothstep(.38,1.05,pixel/radius);
    stone += dot((.18*rim-.22*floorShade)*keep,float4(1.,.82,.66,.91));
    float incidence = sqrt(saturate(mu));
    float3 ivory = float3(1.,.947,.846)*stone*(.42+.62*incidence);
    float3 earthshine = float3(.016,.022,.034)*stone;
    result = MoonLight*lerp(earthshine,ivory,lit);
}
return result;
"""


def create_night_sky():
    """Return M_NightSky for UV0 quads with constant vertex alpha 0 or 1."""
    assets = ue.EditorAssetLibrary
    name = "M_NightSky"
    path = ROOT + "/" + name
    if assets.does_asset_exist(path):
        existing = assets.load_asset(path)
        if not isinstance(existing, ue.Material):
            raise RuntimeError("Occupied material path " + path)
        return existing
    material = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        name, ROOT, ue.Material, ue.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Cannot create " + path)
    material.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
    material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("opacity_mask_clip_value", .5)

    def node(kind):
        return MEL.create_material_expression(material, kind)

    color = node(ue.MaterialExpressionVertexColor)
    pins = [("Tex", node(ue.MaterialExpressionTextureCoordinate), ""),
            ("Tint", color, ""), ("Lunar", color, "A")]
    for key, value in (("StarLight", .15), ("MoonLight", 2.)):
        parameter = node(ue.MaterialExpressionScalarParameter)
        parameter.set_editor_property("parameter_name", key)
        parameter.set_editor_property("default_value", value)
        parameter.set_editor_property("group", "Night Sky")
        pins.append((key, parameter, ""))

    def connect(label, code, kind, prop):
        shader = node(ue.MaterialExpressionCustom)
        shader.set_editor_property("description", label)
        shader.set_editor_property("output_type", kind)
        for key, source, output in pins:
            MEL.add_custom_input(shader, key)
            if not MEL.connect_material_expressions(source, output, shader, key):
                raise RuntimeError("Cannot connect " + key)
        shader.set_editor_property("code", code)
        if not MEL.connect_material_property(shader, "", prop):
            raise RuntimeError("Cannot connect " + label)

    types = ue.CustomMaterialOutputType
    props = ue.MaterialProperty
    connect("Disk coverage", MASK, types.CMOT_FLOAT1, props.MP_OPACITY_MASK)
    connect("Stars and gibbous moon", LIGHT, types.CMOT_FLOAT3, props.MP_EMISSIVE_COLOR)
    MEL.layout_material_expressions(material)
    errors = MEL.recompile_material(material)
    if errors or not assets.save_loaded_asset(material, False):
        raise RuntimeError(f"Compile or save failed for {path} {errors}")
    return material

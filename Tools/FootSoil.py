"""Add transient boot impressions to Windward's two native soil masters."""
from hashlib import sha256


PREVIOUS = {
    "M_StreamDeposits": "2790ddb4483aaf23ef99bdf2ea22bee686f0b7259697dae69c3ada02aad29b2c",
    "M_Afterwash": "e9a4ddad817dd63aa3ed5bde346401d09c88b423db25ca18400807b40bb6a6a3",
}
PINS = ("SoilPrintCount", "SoilArea") + tuple(
    f"SoilPrint{suffix}{i}" for i in range(8) for suffix in ("", "Dir")
)
MARKER = "SurfaceNormal = normalize(float3(-slope*GrainRelief"


# SoilArea encompasses the sole centres in world cm. Print points supply
# centre XY and fading strength. Directions hold unit XY and support Z.
# Reuse the soil's precomputed pixel footprint (metres) and grain, with
# no extra samples or derivatives in divergent control flow.
PRINTS = """
float2 printDelta=PositionCm.xy-SoilArea.xy;
float printRange=SoilArea.z+20.;
[branch] if (SoilPrintCount>.5 && footprint<.044
           && dot(printDelta,printDelta)<printRange*printRange)
{
    float3 solePoints[8]={POINTS};
    float3 soleAxes[8]={AXES};
    float pixelCm=100.*footprint;
    float feather=.32+.58*pixelCm;
    float fineTread=1.-smoothstep(.56,1.85,pixelCm);
    float visibleSole=1.-smoothstep(1.55,4.4,pixelCm);
    float deepest=0.;
    float2 wall=0.;
    [loop] for (int soleIndex=0; soleIndex<min(8,(int)SoilPrintCount); ++soleIndex)
    {
        float3 stamp=solePoints[soleIndex];
        float2 delta=PositionCm.xy-stamp.xy;
        float3 boot=soleAxes[soleIndex];
        float zGap=abs(PositionCm.z-boot.z);
        [branch] if (dot(delta,delta)<400. && zGap<16. && stamp.z>0.)
        {
            float2 across=float2(-boot.y,boot.x);
            float2 localSole=float2(dot(delta,boot.xy),dot(delta,across));
            // Two rounded contact pads separated by the lifted arch.
            // Heel spans -14 to -5 cm, with a wider toe from -2 to 14.
            float2 heel=localSole-float2(-9.5,0.);
            float2 toe=localSole-float2(6.,0.);
            float2 h=max(abs(heel)-float2(2.,2.35),0.);
            float2 f=max(abs(toe)-float2(3.8,1.55),0.);
            float hEdge=length(h)-2.5;
            float tEdge=length(f)-4.2;
            float edge=min(hEdge,tEdge)+.34*field.w+.16*field.z;
            float pad=1.-smoothstep(-feather,feather,edge);
            // Let the outer welt survive when individual lugs disappear.
            float track=abs(frac((localSole.x+.48*abs(localSole.y))/3.45)-.5);
            float lug=1.-smoothstep(.21,.39,track);
            float rim=smoothstep(-1.42,-.75,edge);
            float tread=lerp(.86,.55+.45*max(lug,rim),fineTread);
            float press=saturate(stamp.z)*(1.-smoothstep(6.,16.,zGap))*pad*tread;
            // Crossed tracks must not keep darkening. The strongest
            // impression supplies both its shade and inward-facing rim.
            if (press>deepest)
            {
                deepest=press;
                float2 face=hEdge<tEdge ? h*sign(heel) : f*sign(toe);
                face*=rsqrt(.01+dot(face,face));
                wall=(boot.xy*face.x+across*face.y)*smoothstep(-1.65,-.48,edge);
            }
        }
    }
    float transfer=saturate(max(LOCAL_WET,absorption));
    float markGain=deepest*visibleSole*(1.-.46*stone);
    shade*=1.-markGain*(.245+.18*transfer);
    rough-=markGain*(.022+.085*transfer);
    slope+=wall*(.34*markGain);
}
""".replace("POINTS", ",".join(k + ".rgb" for k in PINS[2::2])).replace(
    "AXES", ",".join(k + ".rgb" for k in PINS[3::2]))


def layer(name):
    wet = "max(damp,soak*gravel)" if name == "M_StreamDeposits" else "damp"
    return PRINTS.replace("LOCAL_WET", wet)


def contact(code, name):
    """Accept only the reviewed terrain expression or our exact upgrade."""
    old = code.replace("\r", "")
    insert = layer(name)
    stock = old.replace(insert + MARKER, MARKER, 1)
    if stock.count(MARKER) != 1 or sha256(stock.encode()).hexdigest() != PREVIOUS.get(name):
        raise ValueError("Review edited terrain surface on " + name)
    return stock.replace(MARKER, insert + MARKER)


def check_pins(names, installed):
    existing = [str(name).casefold() for name in names]
    for key in PINS:
        if existing.count(key.casefold()) != int(installed):
            raise ValueError("Review soil print wiring at " + key)


def upgrade():
    """Run in the UE editor. Inspect both masters before editing either."""
    import unreal as u
    from CoastMaterials import MEL, ROOT

    assets = u.EditorAssetLibrary
    jobs = []
    prop = u.MaterialProperty
    for name in PREVIOUS:
        mat = assets.load_asset(ROOT + "/" + name)
        instance = assets.load_asset(ROOT + "/MI_" + name[2:])
        if (not isinstance(mat, u.Material) or not isinstance(instance, u.MaterialInstanceConstant)
                or instance.get_editor_property("parent") != mat):
            raise ValueError("Review Windward terrain binding for " + name)
        node = MEL.get_material_property_input_node(mat, prop.MP_BASE_COLOR)
        if (not isinstance(node, u.MaterialExpressionCustom)
                or MEL.get_material_property_input_node(mat, prop.MP_NORMAL) != node
                or MEL.get_material_property_input_node(mat, prop.MP_ROUGHNESS) != node):
            raise ValueError("Review soil surface outputs on " + name)
        old = node.get_editor_property("code").replace("\r", "")
        code = contact(old, name)
        check_pins(MEL.get_material_expression_input_names(node), old == code)
        if old != code:
            params = list(MEL.get_scalar_parameter_names(mat)) + list(MEL.get_vector_parameter_names(mat))
            check_pins(params, False)
            jobs.append((mat, node, code))

    for mat, node, code in jobs:
        for i, key in enumerate(PINS):
            cls = u.MaterialExpressionScalarParameter if i == 0 else u.MaterialExpressionVectorParameter
            pin = MEL.create_material_expression(mat, cls, -2200, 4500 + 160*i)
            pin.set_editor_property("parameter_name", key)
            pin.set_editor_property("group", "Soil contact")
            pin.set_editor_property("default_value", 0. if i == 0 else u.LinearColor(0., 0., 0., 0.))
            MEL.add_custom_input(node, key)
            if not MEL.connect_material_expressions(pin, "", node, key):
                raise RuntimeError("Cannot connect " + key)
        node.set_editor_property("code", code)
        check_pins(MEL.get_material_expression_input_names(node), True)
        errors = MEL.recompile_material(mat)
        if errors or node.get_editor_property("code").replace("\r", "") != code:
            raise RuntimeError(f"Cannot compile soil prints on {mat}: {errors}")
    for mat, _, _ in jobs:
        if not assets.save_loaded_asset(mat, False):
            raise RuntimeError(f"Cannot save {mat}")
    u.log(f"GENESIS_FOOT_SOIL authored={len(jobs)}")

"""Author MI_StrandSand from WildFloor without touching the original assets.

Ground Color.A is continuous sand potential (0 rock, 1 sand). RunupCm is
the slowly receding high water mark above SeaLevelCm, not wave elevation.
"""

from WildFloor import FLOOR


CONTROLS = {
    "SandBlend": 1., "SandMineralTint": (.297, .212, .124),
    "SandRippleRelief": .82, "SandPebbles": .72,
    "RunupCm": 0., "WetEdgeBreakupCm": 18., "WetEdgeBlendCm": 37.,
}


BAND = """
// Keep the original turf boundary. On the lower strand, erode the coarse
// sediment boundary with the same fields that colour the substrate.
float coastHeight = heightM+1.75*soilBand;
float inland = smoothstep(1.38,3.86,coastHeight);
float turf = (1.-stone)*inland;
float coast = saturate(SandBlend)*(1.-inland);
float sandMask = 0., wetSand = 0., varnish = 0.;
[branch] if (coast>0.)
{
    float deposit = smoothstep(.07,.93,SandPotential+.23*field.x+.17*field.z+.08*field.w);
    sandMask = coast*deposit*(1.-stone);
    stone = lerp(stone,1.,coast*(1.-deposit));
    float edgeCm = 100.*heightM - clamp(RunupCm,0.,500.)
                 + clamp(WetEdgeBreakupCm,0.,100.)*dot(field,float4(1.25,.81,.37,.16));
    float blendCm = clamp(WetEdgeBlendCm,2.,150.);
    wetSand = 1.-smoothstep(-.33*blendCm,.67*blendCm,edgeCm);
    varnish = 1.-smoothstep(0.,blendCm,abs(edgeCm));
    damp = lerp(damp,wetSand,sandMask);
}
"""


SEDIMENT = """
[branch] if (sandMask>0.)
{
    // Iron-rich and pale quartz drifts overlap at different wavelengths.
    float mineral = saturate(.48+.71*field.x-.44*field.y+.25*field.z);
    float3 tint = SandMineralTint.rgb*lerp(float3(.73,.80,.90),float3(1.18,1.21,1.28),mineral);
    float wash = smoothstep(-.24,.14,heightM)*wetSand;
    float strata = .91+.14*field.y+.18*field.z+.17*field.w;
    float2 bedSlope = .37*slope;
    float bedRough = DryRoughness+.08*field.y-.46*wetSand-.09*wash-.06*varnish;
    float nearBed = 1.-smoothstep(.035,.135,footprint);
    [branch] if (nearBed>0.)
    {
        // Two bent wave trains share a drift direction and break apart in
        // patches. Filter before their narrow ridges become subpixel.
        float2 a = float2(.848,-.53);
        float2 b = float2(.486,-.874);
        float2 phase = float2(dot(uv,a)*24.6,dot(uv,b)*16.7)
                     + field.xy*float2(6.1,4.8)+field.yx*float2(2.8,2.3);
        float2 wave, grade;
        sincos(phase,wave,grade);
        float2 weight = float2(.58+.63*field.x,.42-.63*field.x);
        float crest = dot(weight,wave);
        float ripple = nearBed*clamp(SandRippleRelief,0.,2.)*(1.-.64*wash)
                     *smoothstep(-.43,.16,field.y+.42*field.x);
        bedSlope += ripple*(a*weight.x*grade.x+b*weight.y*grade.y)*(.59+.29*crest);
        strata += ripple*(.063*crest-.048*saturate(-2.*crest));
        bedRough += .036*crest*ripple;
    }
    // Resolve scattered dark grains and shell fragments only at arm's length.
    float micro = 1.-smoothstep(.002,.008,footprint);
    [branch] if (micro>0.)
    {
        float2 g = uv*109.+field.zw*2.;
        uint2 cell = asuint((int2)floor(g));
        uint h = cell.x*0x8da6b343u ^ cell.y*0xd8163841u;
        h = (h^(h>>16u))*0x7feb352du;
        float3 chip = float3((h>>uint3(8,16,24))&255u)/255.;
        float2 q = frac(g)-.5+.38*(chip.xy-.5);
        float speck = micro*(1.-smoothstep(.006,.092,dot(q,q)));
        strata += speck*(chip.z-.51)*.64;
        bedSlope -= speck*q*2.5;
        bedRough += speck*(chip.z-.67)*.19;
    }
    base = lerp(base,tint,sandMask);
    rough = lerp(rough,bedRough,sandMask);
    shade = lerp(shade,strata*(1.-.49*wetSand),sandMask);
    slope = lerp(slope,bedSlope,sandMask);
    relief = lerp(relief,1.-.27*wetSand,sandMask);
}
"""


def transform(code):
    """Extend only the known WildFloor layer. Retain rain and output wiring."""
    code = code.replace("\r\n", "\n")
    if code.count(FLOOR) != 1 or "SandPotential" in code:
        raise RuntimeError("Review edited WildFloor before deriving the beach")
    edits = (
        ("float turf = (1.-stone)*smoothstep(1.38,3.86,heightM+1.75*soilBand);", BAND),
        ("// Two independent scatters", SEDIMENT + "// Two independent scatters"),
        ("float mask = loose*visibility*scatter*fade;", """
        float shellBed = smoothstep(-.28,.20,.77*field.x-.65*field.y+.23*field.z);
        float density = saturate(SandPebbles)*(.17+.83*shellBed)*(.52+.48*j);
        float mask = loose*visibility*fade*lerp(scatter,density*step(.21,h.z),sandMask);"""),
    )
    for token, replacement in edits:
        if code.count(token) != 1:
            raise RuntimeError("Unexpected WildFloor layer " + token)
        code = code.replace(token, replacement)
    return code


def create_strand_sand():
    """Return MI_StrandSand, with all existing MI_WildFloor overrides."""
    import unreal as ue
    from CoastMaterials import MEL, ROOT

    assets = ue.EditorAssetLibrary
    tools = ue.AssetToolsHelpers.get_asset_tools()
    prop = ue.MaterialProperty.MP_BASE_COLOR

    def derive(name, kind, source_name, parent=None):
        path = ROOT + "/" + name
        if assets.does_asset_exist(path):
            saved = assets.load_asset(path)
            if not isinstance(saved, kind) or (parent and saved.get_editor_property("parent") != parent):
                raise RuntimeError("Occupied " + path)
            return saved
        source = assets.load_asset(ROOT + "/" + source_name)
        if not isinstance(source, kind):
            raise RuntimeError("Check " + source_name)
        if parent:
            if source.get_editor_property("parent") != assets.load_asset(ROOT + "/M_WildFloor"):
                raise RuntimeError("Review WildFloor instance parent")
        else:
            old = MEL.get_material_property_input_node(source, prop)
            if not isinstance(old, ue.MaterialExpressionCustom):
                raise RuntimeError("Expected custom WildFloor surface")
            code = transform(old.get_editor_property("code"))
        result = tools.duplicate_asset(name, ROOT, source)
        if not result or result == source:
            raise RuntimeError("Cannot derive " + path)
        if parent:
            MEL.set_material_instance_parent(result, parent)
            MEL.update_material_instance(result)
        else:
            node = MEL.get_material_property_input_node(result, prop)
            if not node or node == old:
                raise RuntimeError("Expected independent StrandSand graph")

            def pin(key, value, output=""):
                MEL.add_custom_input(node, key)
                if not MEL.connect_material_expressions(value, output, node, key):
                    raise RuntimeError("Cannot connect " + key)

            pin("SandPotential", MEL.create_material_expression(result, ue.MaterialExpressionVertexColor), "A")
            for key, value in CONTROLS.items():
                vector = isinstance(value, tuple)
                cls = ue.MaterialExpressionVectorParameter if vector else ue.MaterialExpressionScalarParameter
                knob = MEL.create_material_expression(result, cls)
                knob.set_editor_property("parameter_name", key)
                knob.set_editor_property("default_value", ue.LinearColor(*value, 1.) if vector else value)
                knob.set_editor_property("group", "Strand")
                pin(key, knob)
            node.set_editor_property("code", code)
            MEL.layout_material_expressions(result)
            errors = MEL.recompile_material(result)
            if errors:
                raise RuntimeError(f"Cannot compile {name} {errors}")
        if not assets.save_loaded_asset(result, False):
            raise RuntimeError("Cannot save " + path)
        return result

    master = derive("M_StrandSand", ue.Material, "M_WildFloor")
    return derive("MI_StrandSand", ue.MaterialInstanceConstant, "MI_WildFloor", master)

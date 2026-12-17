"""Author a stone override for Windward, leaving mesh slots and collision intact."""


STONE = """
float3 p = PositionCm.xyz*.01;
float3 localM = LocalCm.xyz*.01;
float3 n = normalize(RockNormal.xyz);
float3 dpdx = ddx(p);
float3 dpdy = ddy(p);
float footprint = max(length(dpdx),length(dpdy));

// Sample the volume through the stone. Even the tilted top and duplicated
// seam use the same field. Smooth compact kernels meet at tetrahedron faces.
float4 field = 0.;
float frequency = 1.34;
[unroll] for (int i=0; i<4; ++i)
{
    float3 q = p*frequency;
    float3 cell = floor(q+(q.x+q.y+q.z)/3.);
    float3 r = q-cell+(cell.x+cell.y+cell.z)/6.;
    float3 rank = step(r.yzx,r);
    float3 one = min(rank,1.-rank.zxy);
    float3 two = max(rank,1.-rank.zxy);
    float4 cx = float4(0.,one.x,two.x,1.);
    float4 cy = float4(0.,one.y,two.y,1.);
    float4 cz = float4(0.,one.z,two.z,1.);
    float4 shift = float4(0.,1.,2.,3.)/6.;
    float4 x = r.x-cx+shift;
    float4 y = r.y-cy+shift;
    float4 z = r.z-cz+shift;
    float4 w = max(.5-x*x-y*y-z*z,0.);
    float4 weight = w*w*w;
    uint3 seed = asuint((int3)cell);
    uint4 bits = ((seed.x+(uint4)cx)*0x8da6b343u)
               ^ ((seed.y+(uint4)cy)*0xd8163841u)
               ^ ((seed.z+(uint4)cz)*0xcb1ab31fu);
    bits = (bits^(bits>>16u))*0x7feb352du;
    bits ^= bits>>15u;
    float4 h = float4(bits>>8u)*(1./16777216.)-.5;
    float keep = 1.-smoothstep(.18,.65,footprint*frequency);
    field[i] = keep*dot(weight,h)/max(.001,dot(weight,float4(1.,1.,1.,1.)));
    frequency *= 3.96;
}

// Beds follow the tilted shoulder in GroveArt. A pale inclusion cuts
// across the darker split faces. Filter their widths at a grazing view.
float bed = dot(localM,float3(-.18,.067,1.));
float fissure = bed-.39-.29*Variation+dot(field,float4(.093,.054,.019,.004));
float joint = dot(localM,float3(.79,.52,-.24))-.37+.86*Variation
            + dot(field,float4(.071,.042,.013,.003));
float seam = bed-.20-.08*Variation+.17*localM.y+.047*field.x+.028*field.z;
float3 distances = float3(fissure,joint,seam);
float3 width = float3(.026,.014,.021)*clamp(VeinWidth,.25,2.);
float3 pixel = fwidth(distances);
float3 veins = 1.-smoothstep(.16*width,width+.46*pixel,abs(distances));
veins *= 1.-smoothstep(.62,3.15,pixel/width);
float broken = smoothstep(-.28,.08,field.x+.83*field.y-.37*field.z);
float split = max(veins.x*(.53+.47*broken),veins.y*broken);
float quartz = veins.z*smoothstep(-.13,.22,field.y+.71*field.z);

// Island.cpp buries the pivot by about 15 local centimetres. Approximate
// the dirt line from local elevation with loose sediment in hollows.
float mud = 1.-smoothstep(.13,.39,localM.z+.12*field.x+.11*field.y+.054*field.z);
mud *= saturate(ContactDirt);
float upward = smoothstep(.07,.89,n.z);
float colony = dot(field,float4(.42,.87,.55,.32))+.31*upward-.29;
float moss = saturate(LichenCover)*smoothstep(.009,.19,colony)
           * (.36+.64*upward)*(1.-mud)*(1.-.73*split);
float grit = dot(field,float4(.18,.32,.61,.85));
float speck = smoothstep(.22,.45,field.w+.27*field.z);
float rust = smoothstep(-.22,.25,field.x+.53*field.y+.11*Variation);
float3 mineral = lerp(float3(.53,.63,.72),float3(.99,.79,.61),rust);
float3 base = Palette.rgb*mineral*(.81+.29*Variation)*clamp(1.+grit,.4,1.65);
base = lerp(base,float3(.36,.33,.281),saturate(.34*speck+.72*quartz));
base = lerp(base,float3(.067,.044,.026)*(.89+.66*field.z),.76*mud);
base *= 1.-.72*split;
float3 lichen = lerp(float3(.063,.086,.032),float3(.245,.247,.112),saturate(.47+grit));
base = lerp(base,lichen,moss);

// Compute a surface gradient from world-space pixel edges. No tangent UVs
// or geometry offsets. Limit grazing derivatives on the smoothed silhouette.
float damp = saturate(GroundWetness)*(.84+.16*upward)*(1.-.38*moss);
float height = dot(field,float4(.034,.015,.005,.0019))
             -.007*split+.002*quartz+.0026*moss-.0009*speck;
float3 u = cross(dpdy,n);
float3 v = cross(n,dpdx);
float area = dot(dpdx,u);
float invArea = area/(area*area+.006*dot(dpdx,dpdx)*dot(dpdy,dpdy)+1.e-15);
float3 gradient = (u*ddx(height)+v*ddy(height))*invArea;
SurfaceNormal = normalize(n-gradient*clamp(StoneRelief,0.,2.)*rsqrt(1.+dot(gradient,gradient)));
SurfaceRough = clamp(Roughness+.17*grit-.18*quartz-.17*speck+.09*moss+.08*split-.37*damp,.17,.99);
return saturate(base*Tint.rgb*(1.-.35*damp));
"""


def create_stone_detail():
    """Return MI_StoneDetail for a HISM override. Never edit the original mesh."""
    import unreal as ue
    from CoastMaterials import MEL, ROOT

    assets = ue.EditorAssetLibrary
    tools = ue.AssetToolsHelpers.get_asset_tools()
    mesh = assets.load_asset(ROOT + "/SM_BoulderFit")
    source = assets.load_asset(ROOT + "/M_Boulder")
    if (not isinstance(mesh, ue.StaticMesh) or not isinstance(source, ue.Material)
            or mesh.get_material(0) != source):
        raise RuntimeError("Check the fitted boulder and its material slot")
    name = "M_StoneDetail"
    path = ROOT + "/" + name
    if assets.does_asset_exist(path):
        master = assets.load_asset(path)
        if not isinstance(master, ue.Material):
            raise RuntimeError("Occupied " + path)
    else:
        prop = ue.MaterialProperty
        old = MEL.get_material_property_input_node(source, prop.MP_BASE_COLOR)
        expected = {"Palette", "Tint", "Variation", "PositionCm"}
        if (not isinstance(old, ue.MaterialExpressionCustom)
                or not expected.issubset(MEL.get_material_expression_input_names(old))
                or "float grain = sin(" not in old.get_editor_property("code")):
            raise RuntimeError("Inspect the source boulder shader before deriving stone")
        master = tools.duplicate_asset(name, ROOT, source)
        if not master or master == source:
            raise RuntimeError("Cannot duplicate M_Boulder")
        surface = MEL.get_material_property_input_node(master, prop.MP_BASE_COLOR)
        roughness = MEL.get_material_property_input_node(master, prop.MP_ROUGHNESS)
        if (not surface or surface == old or not isinstance(roughness, ue.MaterialExpressionScalarParameter)
                or roughness == MEL.get_material_property_input_node(source, prop.MP_ROUGHNESS)):
            raise RuntimeError("Expected independent stone expressions")
        master.set_editor_property("tangent_space_normal", False)

        def pin(key, node, output=""):
            MEL.add_custom_input(surface, key)
            if not MEL.connect_material_expressions(node, output, surface, key):
                raise RuntimeError("Cannot connect " + key)

        pin("Roughness", roughness)
        pin("LocalCm", MEL.create_material_expression(master, ue.MaterialExpressionLocalPosition), "XYZ")
        pin("RockNormal", MEL.create_material_expression(master, ue.MaterialExpressionVertexNormalWS))
        for key, value in (("StoneRelief", 1.), ("VeinWidth", 1.), ("ContactDirt", .92),
                           ("LichenCover", .86), ("GroundWetness", 0.)):
            node = MEL.create_material_expression(master, ue.MaterialExpressionScalarParameter)
            node.set_editor_property("parameter_name", key)
            node.set_editor_property("group", "Stone")
            node.set_editor_property("default_value", value)
            pin(key, node)
        MEL.add_custom_output(surface, "SurfaceNormal", ue.CustomMaterialOutputType.CMOT_FLOAT3)
        MEL.add_custom_output(surface, "SurfaceRough", ue.CustomMaterialOutputType.CMOT_FLOAT1)
        surface.set_editor_property("code", STONE)
        for output, target in (("SurfaceNormal", prop.MP_NORMAL), ("SurfaceRough", prop.MP_ROUGHNESS)):
            if not MEL.connect_material_property(surface, output, target):
                raise RuntimeError("Cannot connect " + output)
        MEL.layout_material_expressions(master)
        errors = MEL.recompile_material(master)
        if errors or not assets.save_loaded_asset(master, False):
            raise RuntimeError(f"Compile or save failed for {path}: {errors}")

    name = "MI_StoneDetail"
    path = ROOT + "/" + name
    if assets.does_asset_exist(path):
        instance = assets.load_asset(path)
        if not isinstance(instance, ue.MaterialInstanceConstant) or instance.get_editor_property("parent") != master:
            raise RuntimeError("Occupied " + path)
        return instance
    instance = tools.create_asset(name, ROOT, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    if not instance:
        raise RuntimeError("Cannot create " + path)
    MEL.set_material_instance_parent(instance, master)
    MEL.update_material_instance(instance)
    if not assets.save_loaded_asset(instance, False):
        raise RuntimeError("Cannot save " + path)
    return instance

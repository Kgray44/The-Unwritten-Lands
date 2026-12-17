"""Add brushing and lingering pressure to Windward's native marram WPO."""
from hashlib import sha256


MATERIAL = "M_StoneGrass"
PREVIOUS = "84e5bcae98b55e44e4c9f5ed4803182951b4136edf91bf808651fb3cbd2b43d2"
MARKER = "bend -= up*dot(bend,up);"
SCALARS = ("GrassLegCount", "GrassPrintCount")
VECTORS = ("GrassArea",) + tuple(
    f"Grass{kind}{suffix}{i}"
    for kind in ("Leg", "Print") for i in range(8) for suffix in ("", "Dir")
)


def _array(prefix):
    return "{" + ",".join(f"{prefix}{i}.rgb" for i in range(8)) + "}"


# The MID supplies two dense lists. Points encode world XY in cm and
# pressure (0..1), directions encode unit XY heading and ground Z in cm.
# The CPU releases old prints, so disappearing records need no shader clock.
CONTACT = """
// Brush the individual blade at its undeformed XY projected onto the
// planting plane. A marram patch can span several strides.
float3 grassBase = plantFrame.M[3].xyz + plantFrame.PostTranslation.xyz
                 + rel - axes[2]*LocalCm.z;
float2 grassDelta = grassBase.xy-GrassArea.xy;
float grassRange = GrassArea.z+40.;
[branch] if ((GrassLegCount>.5 || GrassPrintCount>.5) && weight>0.
          && (GrassArea.z<=0. || dot(grassDelta,grassDelta)<grassRange*grassRange))
{
    float2 pressed = 0.;
    float pressure = 0.;
    float3 legPoints[8]=LEGS;
    float3 legAxes[8]=LEG_AXES;
    [loop] for (int legIndex=0; legIndex<min(8,(int)GrassLegCount); ++legIndex)
    {
        float3 legPoint=legPoints[legIndex];
        float2 d=grassBase.xy-legPoint.xy;
        float d2=dot(d,d);
        [branch] if (d2<1600.)
        {
            float3 travel=legAxes[legIndex];
            float gain=saturate(legPoint.z)*(1.-smoothstep(64.,1600.,d2))
                      *(1.-smoothstep(18.,48.,abs(grassBase.z-travel.z)));
            // Part on either side of the shin and carry the centre
            // forward. The soft axis prevents a snap at the midline.
            float2 lateral=d-travel.xy*dot(d,travel.xy);
            float2 outward=lateral*rsqrt(dot(lateral,lateral)+36.);
            pressed+=gain*(1.26*travel.xy+2.45*outward);
            pressure+=gain;
        }
    }
    float3 prints[8]=PRINTS;
    float3 printAxes[8]=PRINT_AXES;
    [loop] for (int printIndex=0; printIndex<min(8,(int)GrassPrintCount); ++printIndex)
    {
        float3 stamp=prints[printIndex];
        float2 d=grassBase.xy-stamp.xy;
        [branch] if (dot(d,d)<625.)
        {
            float3 sole=printAxes[printIndex];
            float along=dot(d,sole.xy);
            float across=dot(d,float2(-sole.y,sole.x));
            float ellipse=along*along/625.+across*across/196.;
            float gain=saturate(stamp.z)*(1.-smoothstep(.11,1.,ellipse))
                      *(1.-smoothstep(11.,28.,abs(grassBase.z-sole.z)));
            pressed+=gain*4.6*sole.xy;
            pressure+=gain;
        }
    }
    // Let wind return as the boot lifts. Bound overlapping footprints
    // before the original tangent projection and stone clearance cap.
    bend*=1.-.94*saturate(pressure);
    bend.xy+=pressed*(weight/max(1.,pressure));
}
"""
for kind in ("Leg", "Print"):
    CONTACT = CONTACT.replace(kind.upper() + "S", _array("Grass" + kind))
    CONTACT = CONTACT.replace(kind.upper() + "_AXES", _array("Grass" + kind + "Dir"))


def contact(code):
    """Only accept the reviewed motion or the exact result of this upgrade."""
    old = code.replace("\r", "")
    stock = old.replace(CONTACT + MARKER, MARKER, 1)
    if stock.count(MARKER) != 1 or sha256(stock.encode()).hexdigest() != PREVIOUS:
        raise ValueError("Review edited marram WPO before adding contact")
    return stock.replace(MARKER, CONTACT + MARKER)


def check_pins(names, installed):
    existing = [str(name).casefold() for name in names]
    for name in SCALARS + VECTORS:
        if existing.count(name.casefold()) != int(installed):
            raise ValueError("Review incomplete grass contact wiring at " + name)


def upgrade():
    """Run in the UE editor. Preserve surface, wind controls and map bindings."""
    import unreal as u
    from CoastMaterials import MEL, ROOT

    assets = u.EditorAssetLibrary
    mat = assets.load_asset(ROOT + "/" + MATERIAL)
    if not isinstance(mat, u.Material):
        raise ValueError("Missing Windward grass master")
    node = MEL.get_material_property_input_node(mat, u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    if not isinstance(node, u.MaterialExpressionCustom):
        raise ValueError("Expected the native custom marram WPO")
    old = node.get_editor_property("code").replace("\r", "")
    code = contact(old)
    check_pins(MEL.get_material_expression_input_names(node), old == code)
    if old == code:
        u.log("GENESIS_FOOT_GRASS authored=0")
        return mat

    existing = list(MEL.get_scalar_parameter_names(mat)) + list(MEL.get_vector_parameter_names(mat))
    check_pins(existing, False)
    for i, key in enumerate(SCALARS + VECTORS):
        scalar = key in SCALARS
        cls = u.MaterialExpressionScalarParameter if scalar else u.MaterialExpressionVectorParameter
        param = MEL.create_material_expression(mat, cls, -2120, 2120 + i*160)
        param.set_editor_property("parameter_name", key)
        param.set_editor_property("group", "Grass contact")
        param.set_editor_property("default_value", 0. if scalar else u.LinearColor(0., 0., 0., 0.))
        MEL.add_custom_input(node, key)
        if not MEL.connect_material_expressions(param, "", node, key):
            raise RuntimeError("Cannot connect " + key)
    node.set_editor_property("code", code)
    check_pins(MEL.get_material_expression_input_names(node), True)
    errors = MEL.recompile_material(mat)
    if errors or node.get_editor_property("code").replace("\r", "") != code:
        raise RuntimeError(f"Cannot compile {MATERIAL} contact: {errors}")
    if not assets.save_loaded_asset(mat, False):
        raise RuntimeError("Cannot save " + MATERIAL)
    u.log("GENESIS_FOOT_GRASS authored=1")
    return mat

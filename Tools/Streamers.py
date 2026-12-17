"""Break bright ovals into short seams carried by the two existing flow packets."""
from DriftingWake import candidate as wake
from Estuary import displacement, shade
from RillMaterial import surface_code


def streamers(source, rings):
    source = source.replace("\r", "")
    if source != wake(shade(surface_code(rings)), rings):
        raise ValueError("Review edited M_CreekWake before deriving streamers")
    edits = (
        ("float traces = 0.;", "float traces = 0.;\nfloat ribbons = 0.;"),
        ("    traces += w*lineMask", """    // Follow the folded edges of a current lane, with gaps where
    // the crest falls apart. Leave the broader flecks for footfalls.
    float seam = abs(crossBand+.49*riffle+.26*bend.y);
    float crestPatch = smoothstep(.21,1.43,g+.52*riffle+.38*bend.x-.23*bend.y);
    float strand = 1.-smoothstep(.035,.27+.09*shear,seam);
    ribbons += w*crestPatch*(.07+.93*strand);
    traces += w*lineMask"""),
        ("float foam = WhiteWater*flecks*", """// Let the narrow strands disappear before they become subpixel.
float ribbonDetail = 1.-smoothstep(.008,.028,footprint);
float foam = WhiteWater*lerp(flecks,ribbons,ribbonDetail)*"""),
    )
    for marker, replacement in edits:
        if source.count(marker) != 1:
            raise ValueError("Unexpected wake marker " + marker)
        source = source.replace(marker, replacement)
    return source


def create():
    import unreal as u
    from CoastMaterials import ROOT, MEL
    from Spindrift import assets, tools, finish
    from Wash import RINGS
    colour = u.MaterialProperty.MP_BASE_COLOR
    offset = u.MaterialProperty.MP_WORLD_POSITION_OFFSET

    def read(material, prop):
        node = MEL.get_material_property_input_node(material, prop)
        return node.get_editor_property("code").replace("\r", "")

    base = assets.load_asset(ROOT + "/M_CreekWake")
    assert read(base, offset) == displacement()
    code = streamers(read(base, colour), RINGS)
    name = "M_CreekStreamers"
    if assets.does_asset_exist(ROOT + "/" + name):
        variant = assets.load_asset(ROOT + "/" + name)
        assert read(variant, colour) == code and read(variant, offset) == displacement()
        return variant
    variant = tools.duplicate_asset(name, ROOT, base)
    node = MEL.get_material_property_input_node(variant, colour)
    assert variant != base and node != MEL.get_material_property_input_node(base, colour)
    node.set_editor_property("code", code)
    return finish(variant)

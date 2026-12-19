"""Opt-in read-only check for Core's Windward PIE route, outside the CSV window."""
import math

ROOT = "/Game/UnwrittenLands/Verdant/Aesthetica/"
WATERSHED = "Valley/MI_Watershed"
ESCARPMENT = "Escarpment/MI_Escarpment"
FRACTURE = "Fracture/MI_Fracture"
HUMUS = "Humus/MI_Humus"
FACIES = "Facies/MI_Facies"
CATCHMENT = "Catchment/MI_Catchment"


def path(stem):
    return ROOT + stem + "." + stem.rsplit("/", 1)[-1]


def check_bound(material, name, wetness, u):
    if not isinstance(material, u.MaterialInstanceDynamic):
        raise ValueError("Missing wet surface MID for " + name)
    if material.get_editor_property("parent").get_path_name() != path(name):
        raise ValueError("Unexpected parent for " + name)
    applied = material.get_scalar_parameter_value("GroundWetness")
    if not 0 <= applied <= 1 or not math.isclose(applied, wetness, abs_tol=.016):
        raise ValueError(f"{name} wetness {applied} expected {wetness}")
    if not 0 < material.get_scalar_parameter_value("SurfaceMix") <= 1:
        raise ValueError("Disabled new shading on " + name)
    rock = name in ("F1/MI_Gneiss", "F3/MI_Shoulder")
    sets = [("Va", "F1", "Gneiss" if rock else "Duff")]
    if name in ("F2/MI_Shingle", WATERSHED, ESCARPMENT, FRACTURE, HUMUS, FACIES, CATCHMENT):
        sets.append(("Vb", "F2", "Shingle"))
        if not 0 < material.get_scalar_parameter_value("PebbleMix") <= 1:
            raise ValueError("Disabled shingle layer")
    if name in ("F4/MI_Bedrock","F4B/MI_Bedrock", WATERSHED, ESCARPMENT, FRACTURE, HUMUS, FACIES, CATCHMENT):
        sets.append(("Vc", "F1", "Gneiss"))
        if not 0 < material.get_scalar_parameter_value("CliffMix") <= 1:
            raise ValueError("Disabled cliff layer")
        if not math.isclose(material.get_scalar_parameter_value("CliffTileCm"), 128.):
            raise ValueError("Unexpected cliff scale")
    for prefix, edition, kind in sets:
        for channel in ("Base", "Normal", "ORH"):
            texture = material.get_texture_parameter_value(prefix + channel + "Map")
            target = path(f"{edition}/T_{kind}_{channel}")
            if not texture or texture.get_path_name() != target:
                raise ValueError("Wrong live texture, expected " + target)
    return applied


def check_wildwood_uv(points, habitat):
    """Read back the installed 204 UV0. Run after timing, on the exact c28d665d route."""
    # Ground local cm and Wildwood::Habitat potentials from CatchmentSurvey.
    # No assumptions about vertex order or the number of added creek points.
    expected = {(1200,0,1178):(.24487247,.58546007), (3600,0,940):(.08844355,.11009980),
                (4800,0,827):(.77184725,.22815277), (5600,0,751):(.54254955,.45745048),
                (4000,-400,890):(.29364180,.54887170), (5200,400,799):(.61268690,.38731316)}
    if len(points)!=len(habitat) or len(points)<257*257:
        raise ValueError("Missing Wildwood ground or partial UV0")
    found = set()
    for p,uv in zip(points,habitat):
        if not (0.<=uv.x<=1. and 0.<=uv.y<=1.):
            raise ValueError("Wildwood habitat outside unit range")
        xyz = (p.x,p.y,p.z)
        key = (round(p.x),round(p.y),round(p.z))
        if key in expected and math.dist(xyz,key)<.05:
            if math.dist((uv.x,uv.y),expected[key])>2.e-5:
                raise ValueError(f"Wrong Wildwood habitat at {key}")
            found.add(key)
    if len(found)!=len(expected):
        raise ValueError(f"Missing Wildwood control points {expected.keys()-found}")
    return len(found)


def verify_watershed(land, escarpment=False, fracture=False, humus=False, facies=False, catchment=False):
    """V8 ground only. Separately require VALLEY_MESH fields=1 and sampled=points."""
    import unreal as u
    air = land.sample_environment(land.get_actor_location())
    if not air.valid or not 0 <= air.wetness <= 1:
        raise ValueError("Missing current island wetness")
    ground, = land.get_components_by_class(u.GenesisTerrain)
    mat = ground.get_material(0)
    if sum((humus,facies,catchment))>1:
        raise ValueError("Choose a single Fracture derivative")
    fracture = fracture or humus or facies or catchment
    target = HUMUS if humus else FRACTURE if fracture else ESCARPMENT if escarpment else WATERSHED
    if facies:
        target = FACIES
    if catchment:
        target = CATCHMENT
    wet = check_bound(mat, target, air.wetness, u)
    mix = mat.get_scalar_parameter_value("ValleyMix")
    if not 0 < mix <= 1 or not 0 < mat.get_scalar_parameter_value("DetailStrength") <= 1:
        raise ValueError("Disabled watershed")
    for k in ("TileCm", "ShingleCm"):
        if not math.isclose(mat.get_scalar_parameter_value(k), 128.):
            raise ValueError("Unexpected watershed scale " + k)
    if escarpment or fracture:
        field = mat.get_texture_parameter_value("VfField")
        if not field or field.get_path_name() != path("Escarpment/T_Fissure_Field"):
            raise ValueError("Wrong cliff section")
        if not math.isclose(mat.get_scalar_parameter_value("SectionM"), 24.) or not (
                0 < mat.get_scalar_parameter_value("SectionRelief") <= 1.5):
            raise ValueError("Cliff scale or relief")
        u.log("VA_ESCARPMENT section_m=24")
    if fracture:
        field = mat.get_texture_parameter_value("VgField")
        if not field or field.get_path_name()!=path("Fracture/T_Fracture_Field"):
            raise ValueError("Wrong rock detail")
        if not (0<mat.get_scalar_parameter_value("JointMix")<=1. and
                0<mat.get_scalar_parameter_value("JointRelief")<=1.6):
            raise ValueError("Disabled rock detail or invalid relief")
        u.log("VA_FRACTURE section_m=12.8")
    if humus:
        amount = mat.get_scalar_parameter_value("HumusMix")
        if not 0 < amount <= 1 or not 0 < mat.get_scalar_parameter_value("LooseCover") <= 1:
            raise ValueError("Disabled ground treatment or loose scatter")
        u.log(f"VA_HUMUS mix={amount:.4f}")
    if facies:
        amount = mat.get_scalar_parameter_value("FaciesMix")
        if not 0 < amount <= 1:
            raise ValueError("Disabled regional treatment")
        u.log(f"VA_FACIES mix={amount:.4f}")
    if catchment:
        amount = mat.get_scalar_parameter_value("CatchmentMix")
        if not math.isclose(amount,1.,abs_tol=1.e-5):
            raise ValueError("Inactive or partial Catchment")
        # This copies the full section. Do not include it in frame timing.
        points,_,_,habitat,_ = u.ProceduralMeshLibrary.get_section_from_procedural_mesh(ground,0)
        anchors = check_wildwood_uv(points,habitat)
        u.log(f"VA_CATCHMENT mix={amount:.4f} uv0={len(habitat)} anchors={anchors}")
    maps = 11 if fracture else 10 if escarpment else 9
    u.log(f"VA_WATERSHED mix={mix:.4f} wet={wet:.4f} maps={maps} tile_cm=128")


def verify(land, edition, shoulder=False):
    """Call once after Windward is ready. Load nothing and mutate no components."""
    import unreal as u
    ground = {"F1": "F1/MI_Duff", "F2": "F2/MI_Shingle", "F4": "F4/MI_Bedrock",
              "F4B": "F4B/MI_Bedrock"}[edition]
    air = land.sample_environment(land.get_actor_location())
    if not air.valid or not 0 <= air.wetness <= 1:
        raise ValueError("Missing current island wetness")
    terrain, = land.get_components_by_class(u.GenesisTerrain)
    soil = check_bound(terrain.get_material(0), ground, air.wetness, u)
    mesh = land.get_editor_property("boulder")
    batches = [c for c in land.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
               if c.get_editor_property("static_mesh") == mesh and c.get_instance_count() > 0]
    fitted, = [c for c in batches if c.get_collision_enabled() == u.CollisionEnabled.QUERY_ONLY]
    washed, = [c for c in batches if c.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION]
    wear = land.get_editor_property("shingle_wear")
    if len(batches) != 2 or not 0 < wear <= 1:
        raise ValueError("Unexpected Windward stone groups or inactive shingle wear")
    stone = "F3/MI_Shoulder" if shoulder else "F1/MI_Gneiss"
    rock = check_bound(fitted.get_material(0), stone, air.wetness, u)
    damp = .28*wear
    gravel = check_bound(washed.get_material(0), stone, damp+(1-damp)*air.wetness, u)
    u.log(f"VA_BOUND {edition} wet={air.wetness:.4f} soil={soil:.4f} rock={rock:.4f} "
          f"shingle={gravel:.4f} fitted={fitted.get_instance_count()} washed={washed.get_instance_count()} "
          f"stone={stone}")


def verify_spall(land, switched=False):
    """Compare the returned transform digest between control and trial, outside timings."""
    from hashlib import sha256
    import unreal as u
    stock = "/Game/UnwrittenLands/Landscape/SM_Scarp.SM_Scarp"
    spall = path("Cove/SM_Spall")
    counts = {stock: 0, spall: 0}
    # Local translations in cm after the original normal sink.
    sites = {(26,5): (9357.700,1834.166,901.271), (28,5): (10282.012,1876.402,874.314),
             (29,5): (10617.826,1979.224,971.647), (29,4): (10615.107,1673.716,483.217)}
    found, poses, rock = set(), [], None
    for c in land.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent):
        mesh = c.get_editor_property("static_mesh")
        if not mesh or mesh.get_path_name() not in counts or not c.get_instance_count():
            continue
        kind = mesh.get_path_name()
        mat = c.get_material(0)
        if (counts[kind] or c.get_collision_enabled()!=u.CollisionEnabled.NO_COLLISION or
                c.get_editor_property("cast_shadow") or not isinstance(mat,u.MaterialInstanceDynamic) or
                mat.get_editor_property("parent").get_path_name()!=
                "/Game/UnwrittenLands/Landscape/M_LittoralBeds.M_LittoralBeds" or
                rock is not None and mat!=rock):
            raise ValueError("Unexpected Scarp batch, contact or wet MID")
        rock = mat
        counts[kind] = c.get_instance_count()
        for i in range(counts[kind]):
            tr = c.get_instance_transform(i,False)
            p = tr.translation
            for cell,expected in sites.items():
                if math.dist((p.x,p.y,p.z),expected)<.05:
                    if cell in found or kind!=(spall if switched else stock):
                        raise ValueError(f"Unexpected replacement at {cell}")
                    found.add(cell)
            pts = [p]+[tr.transform_location(u.Vector(*v)) for v in ((100,0,0),(0,100,0),(0,0,100))]
            poses.append(tuple(round(a*100) for pt in pts for a in (pt.x,pt.y,pt.z)))
    if counts[spall]!=(4 if switched else 0) or sum(counts.values())!=1200 or found!=set(sites):
        raise ValueError(f"Missing accepted cells or changed counts {found} {counts}")
    wet = rock.get_scalar_parameter_value("Wetness")
    if not 0<=wet<=1:
        raise ValueError("Invalid rock wetness")
    digest = sha256(repr(sorted(poses)).encode()).hexdigest()
    u.log(f"VA_SCARP stock={counts[stock]} spall={counts[spall]} wet={wet:.4f} poses={digest}")
    return digest


def _verify_shelves(land, target, prefix, scale):
    """Read the installed shelf and compare wetness with the actual Landscape MID."""
    import unreal as u
    shelf = path(target)
    stock = "/Game/UnwrittenLands/Landscape/M_LittoralBeds.M_LittoralBeds"
    wet, plots = [], []
    for mesh in land.get_components_by_class(u.MeshComponent):
        if mesh.get_num_materials() < 1:
            continue
        mat = mesh.get_material(0)
        if not isinstance(mat, u.MaterialInstanceDynamic):
            continue
        parent = mat.get_editor_property("parent").get_path_name()
        if parent == stock:
            wet.append(mat.get_scalar_parameter_value("Wetness"))
        if parent != shelf:
            continue
        if (not isinstance(mesh, u.ProceduralMeshComponent) or mesh.get_num_sections() != 1 or
                mesh.get_collision_enabled() != u.CollisionEnabled.NO_COLLISION or
                mesh.get_editor_property("cast_shadow")):
            raise ValueError("Unexpected shelf component or contact policy")
        if not math.isclose(mat.get_scalar_parameter_value(scale), 128.):
            raise ValueError("Unexpected ledge scale")
        for suffix in ("Base", "Normal", "ORH"):
            tex = mat.get_texture_parameter_value(prefix+suffix+"Map")
            if not tex or tex.get_path_name() != path("F1/T_Gneiss_"+suffix):
                raise ValueError("Unexpected shelf texture " + suffix)
        plots.append(mat)
    moisture = [mat.get_scalar_parameter_value("Wetness") for mat in plots]
    if not plots or not wet or not all(0 <= w <= 1 and math.isclose(w, wet[0], abs_tol=.001)
                                       for w in wet+moisture):
        raise ValueError(f"Missing or inconsistent Landscape wetness {wet} shelf {moisture}")
    return plots, wet


def verify_ledge(land):
    import unreal as u
    plots, wet = _verify_shelves(land, "F3/MI_Ledge", "Va", "TileCm")
    u.log(f"VA_LEDGE plots={len(plots)} wet={wet[0]:.4f} stock={len(wet)} tile_cm=128")


def verify_outcrop(land, expected=1, edition="F4"):
    import unreal as u
    if edition not in ("F4", "F4B"):
        raise ValueError("Unrecognized bedrock version")
    plots, wet = _verify_shelves(land, edition+"/MI_Outcrop", "Vc", "CliffTileCm")
    terrain, = land.get_components_by_class(u.GenesisTerrain)
    floor = terrain.get_material(0)
    if len(plots) != expected or floor.get_editor_property("parent").get_path_name() != path(edition+"/MI_Bedrock"):
        raise ValueError("Unexpected shelf count or mismatched ground")
    for k, threshold in (("DetailStrength",.88), ("CliffMix",1.), ("SurfaceMix",1.)):
        if not floor.get_scalar_parameter_value(k) >= threshold-1.e-5:
            raise ValueError("Partial ground coverage at the outcrop on " + k)
    for mat in plots:
        for k in ("CliffTileCm", "CliffRelief", "Bedding", "GrainRelief", "WetDarkening", "WetGloss"):
            if not math.isclose(floor.get_scalar_parameter_value(k), mat.get_scalar_parameter_value(k),
                                abs_tol=1.e-5):
                raise ValueError("Ground and outcrop differ on " + k)
        a, b = (m.get_vector_parameter_value("GroundTint") for m in (floor,mat))
        if any(abs(getattr(a,k)-getattr(b,k))>1.e-5 for k in "rgb"):
            raise ValueError("Mismatched GroundTint")
    soil = floor.get_scalar_parameter_value("GroundWetness")
    if not math.isclose(soil, wet[0], abs_tol=.016):
        raise ValueError(f"Ground {soil} differs from settled Landscape wetness {wet[0]}")
    u.log(f"VA_OUTCROP plots={len(plots)} wet={wet[0]:.4f} stock={len(wet)} tile_cm=128 soil={soil:.4f} edition={edition}")

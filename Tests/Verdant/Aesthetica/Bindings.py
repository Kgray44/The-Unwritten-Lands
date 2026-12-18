"""Opt-in read-only check for Core's Windward PIE route, outside the CSV window."""
import math

ROOT = "/Game/UnwrittenLands/Verdant/Aesthetica/"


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
    sets = [("Va", "F1", "Gneiss" if name == "F1/MI_Gneiss" else "Duff")]
    if name == "F2/MI_Shingle":
        sets.append(("Vb", "F2", "Shingle"))
        if not 0 < material.get_scalar_parameter_value("PebbleMix") <= 1:
            raise ValueError("Disabled shingle layer")
    for prefix, edition, kind in sets:
        for channel in ("Base", "Normal", "ORH"):
            texture = material.get_texture_parameter_value(prefix + channel + "Map")
            target = path(f"{edition}/T_{kind}_{channel}")
            if not texture or texture.get_path_name() != target:
                raise ValueError("Wrong live texture, expected " + target)
    return applied


def verify(land, edition):
    """Call once after Windward is ready. Load nothing and mutate no components."""
    import unreal as u
    ground = {"F1": "F1/MI_Duff", "F2": "F2/MI_Shingle"}[edition]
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
    rock = check_bound(fitted.get_material(0), "F1/MI_Gneiss", air.wetness, u)
    damp = .28*wear
    gravel = check_bound(washed.get_material(0), "F1/MI_Gneiss", damp+(1-damp)*air.wetness, u)
    u.log(f"VA_BOUND {edition} wet={air.wetness:.4f} soil={soil:.4f} rock={rock:.4f} "
          f"shingle={gravel:.4f} fitted={fitted.get_instance_count()} washed={washed.get_instance_count()}")

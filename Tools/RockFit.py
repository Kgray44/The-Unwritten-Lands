"""Author one native collision variant without modifying the map or original mesh.

In a dedicated UE editor with Geometry Script enabled, before PIE:

    import RockFit
    mesh = RockFit.create_rock_fit()
    island.set_editor_property("boulder", mesh)  # trial on the editor island

Run PIE with -GroveTest, then call RockFit.probe_rock_fit(game_island) once
the generated HISM is present. Save the map separately after the trial.
"""

import unreal as u


ROOT = "/Game/UnwrittenLands/Environment"
SOURCE = ROOT + "/SM_Boulder"
NAME = "SM_BoulderFit"
TARGET = ROOT + "/" + NAME


def _shape_counts(editor, mesh):
    # UE 5.9 counts boxes, spheres and capsules separately from convex shapes.
    return editor.get_simple_collision_count(mesh), editor.get_convex_collision_count(mesh)


def _signature(editor, mesh):
    lods = tuple((mesh.get_num_vertices(i), mesh.get_num_triangles(i), mesh.get_num_sections(i))
                 for i in range(editor.get_lod_count(mesh)))
    slots = tuple((str(slot.get_editor_property("material_slot_name")), mesh.get_material(i))
                  for i, slot in enumerate(mesh.get_editor_property("static_materials")))
    return lods, slots, tuple(editor.get_lod_screen_sizes(mesh)), editor.get_collision_complexity(mesh)


def create_rock_fit():
    """Return SM_BoulderFit. Existing assets are validated and never rewritten."""
    editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    assets = u.EditorAssetLibrary
    source = assets.load_asset(SOURCE)
    if not isinstance(source, u.StaticMesh) or _shape_counts(editor, source) != (1, 0):
        raise RuntimeError("Review source boulder and original collision before fitting")
    original = _signature(editor, source)
    if not original[0] or not original[1]:
        raise RuntimeError("Source LODs or material slots are unavailable")
    existing = assets.does_asset_exist(TARGET)
    if existing:
        mesh = assets.load_asset(TARGET)
    else:
        # Copy only for analysis. Preserve the source model, authored normals,
        # vertex colours and all LODs by duplicating the static mesh itself.
        lod = u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.SOURCE_MODEL,
                                          lod_index=0)
        options = u.GeometryScriptCopyMeshFromAssetOptions(request_tangents=False)
        dynamic, outcome = u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(
            source, u.DynamicMesh(), options, lod)
        if outcome != u.GeometryScriptOutcomePins.SUCCESS or dynamic.get_triangle_count() == 0:
            raise RuntimeError("Cannot read source model LOD 0")
        fit = u.GeometryScriptCollisionFromMeshOptions(
            method=u.GeometryScriptCollisionGenerationMethod.CONVEX_HULLS,
            auto_detect_spheres=False, auto_detect_boxes=False, auto_detect_capsules=False,
            simplify_hulls=False, max_convex_hulls_per_mesh=1)
        mesh = u.AssetToolsHelpers.get_asset_tools().duplicate_asset(NAME, ROOT, source)
        if not mesh or mesh == source or mesh.get_path_name() != TARGET + "." + NAME:
            raise RuntimeError("Cannot create an independent boulder at " + TARGET)
        # This replaces all simple shapes, invalidates physics data and keeps
        # the inherited simple-as-complex policy. No collision on the source changes.
        u.GeometryScript_Collision.set_static_mesh_collision_from_mesh(dynamic, mesh, fit)

    if not isinstance(mesh, u.StaticMesh) or mesh == source or _signature(editor, mesh) != original:
        raise RuntimeError("Review fitted asset, LODs, slots and trace policy")
    if _shape_counts(editor, mesh) != (0, 1) or _shape_counts(editor, source) != (1, 0):
        raise RuntimeError("Expected one fitted convex shape and the original sphere intact")
    if not existing and not assets.save_loaded_asset(mesh, False):
        raise RuntimeError("Unable to save " + TARGET)
    u.log(f"GENESIS_ROCK_FIT asset={NAME} convex=1 lods={original[0]} slots={len(original[1])}")
    return mesh


def probe_rock_fit(game_island):
    """Verify two exposed shoulders on scaled, tilted game instances in PIE."""
    batch, = (b for b in game_island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
              if b.get_editor_property("static_mesh").get_name() == NAME)
    # GroveArt's positive X edge passes (107.99,0,40.93) and (97.76,0,78.47).
    # Stop before reaching the original sphere. Test the HISM itself so that
    # terrain cannot satisfy the trace. Skip instances obstructed by a neighbour.
    tested = []
    for i in range(min(32, batch.get_instance_count())):
        transform = batch.get_instance_transform(i, True)
        contacts = []
        for z, minimum in ((41., 104.), (70., 96.)):
            start = transform.transform_location(u.Vector(165., 0., z))
            end = transform.transform_location(u.Vector(85., 0., z))
            hit = batch.line_trace_component(start, end, False, False, False)
            if not hit:
                raise RuntimeError(f"Missing boulder shoulder at instance {i}, local z={z}")
            x = transform.inverse_transform_location(hit[0]).x
            if x > 111.:
                break
            if x < minimum:
                raise RuntimeError(f"Recessed boulder hit at instance {i}, x={x}, z={z}")
            contacts.append(round(x, 2))
        if len(contacts) == 2:
            tested.append((i, contacts))
        if len(tested) == 4:
            u.log(f"GENESIS_ROCK_PROBE PASS count={batch.get_instance_count()} contacts={tested}")
            return tested
    raise RuntimeError("Insufficient unobstructed boulder probes")

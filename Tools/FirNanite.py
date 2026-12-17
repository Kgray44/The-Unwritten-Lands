"""Opt-in UE 5.9 fir comparison. Run in an idle editor before PIE.

    from FirNanite import create_fir_nanite
    trial = create_fir_nanite()
    island.set_editor_property("spruce", trial)
    island.set_editor_property("spruce_override", create_nanite_needles())

Only the new mesh and material instance are saved. Restore the prior mesh
and material override after a temporary test. Compare Nanite Mask visualization in the
actual grove, since a built mesh alone cannot confirm runtime eligibility.
"""

import unreal as ue


ROOT = "/Game/UnwrittenLands/Environment"
SOURCE = ROOT + "/SM_Fir"
NAME = "SM_FirNanite"
TARGET = ROOT + "/" + NAME


def _signature(editor, mesh):
    lods = tuple((mesh.get_num_triangles(i), mesh.get_num_sections(i))
                 for i in range(editor.get_lod_count(mesh)))
    slots = tuple((str(slot.get_editor_property("material_slot_name")), mesh.get_material(i))
                  for i, slot in enumerate(mesh.get_editor_property("static_materials")))
    body = mesh.get_editor_property("body_setup")
    if not body or editor.get_simple_collision_count(mesh) != 1 or editor.get_convex_collision_count(mesh):
        raise RuntimeError("Expected the authored single fir trunk collider")
    trunk, = body.get_editor_property("agg_geom").get_editor_property("sphyl_elems")
    capsule = tuple(trunk.get_editor_property(key) for key in ("center", "rotation", "radius", "length"))
    bounds = tuple(mesh.get_editor_property(side + "_bounds_extension") for side in ("positive", "negative"))
    return (lods, tuple(editor.get_lod_screen_sizes(mesh)), slots, bounds,
            editor.get_collision_complexity(mesh), capsule)


def create_fir_nanite():
    """Duplicate the authored fir once. Refuse to replace an existing variant."""
    assets = ue.EditorAssetLibrary
    editor = ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    source = assets.load_asset(SOURCE)
    if not isinstance(source, ue.StaticMesh) or source.get_path_name() != SOURCE + ".SM_Fir":
        raise RuntimeError("Expected the original SM_Fir")
    settings = editor.get_nanite_settings(source)  # by value
    if settings.get_editor_property("enabled"):
        raise RuntimeError("Review the control mesh, Nanite is already enabled")
    original = _signature(editor, source)
    if len(original[0]) != 3 or len(original[2]) != 1:
        raise RuntimeError("Review the source fir LODs and material slots")

    # UE 5.9 StaticMeshBuilder keeps the input for fallback LOD0 at 100% and
    # zero error. Keep authored tangents for the needle material's normal.
    options = dict(enabled=True, explicit_tangents=True,
                   keep_percent_triangles=1.0, trim_relative_error=0.0,
                   generate_fallback=ue.NaniteGenerateFallback.ENABLED,
                   fallback_target=ue.NaniteFallbackTarget.PERCENT_TRIANGLES,
                   fallback_percent_triangles=1.0, fallback_relative_error=0.0)
    for key, value in options.items():
        settings.set_editor_property(key, value)

    existing = assets.does_asset_exist(TARGET)
    if existing:
        mesh = assets.load_asset(TARGET)
    else:
        mesh = ue.AssetToolsHelpers.get_asset_tools().duplicate_asset(NAME, ROOT, source)
    if not isinstance(mesh, ue.StaticMesh) or mesh == source or mesh.get_path_name() != TARGET + "." + NAME:
        raise RuntimeError("Expected an independent mesh at " + TARGET)
    if mesh.get_editor_property("body_setup") == source.get_editor_property("body_setup"):
        raise RuntimeError("The fir duplicate must own its own collision")
    needles = create_nanite_needles()
    if not existing:
        mesh.set_material(0, needles)
        editor.set_nanite_settings(mesh, settings, True)
    actual = editor.get_nanite_settings(mesh)
    for key, value in options.items():
        if actual.get_editor_property(key) != value:
            raise RuntimeError("Review Nanite setting " + key)
    expected = (*original[:2], ((original[2][0][0], needles),), *original[3:])
    if _signature(editor, mesh) != expected or _signature(editor, source) != original:
        raise RuntimeError("Review fallback LODs, slots, bounds or trunk collision")
    triangles = mesh.get_num_nanite_triangles()
    if triangles != original[0][0][0] or triangles <= 0 or mesh.get_num_nanite_vertices() <= 0:
        raise RuntimeError(f"Review Nanite input triangles {triangles} vs LOD0 {original[0][0][0]}")
    if not existing and not assets.save_loaded_asset(mesh, False):
        raise RuntimeError("Could not save " + TARGET)
    ue.log(f"GENESIS_NANITE asset={NAME} source_triangles={triangles} fallback={original[0]} "
           f"sizes={original[1]} slots={len(original[2])} existing={existing}")
    return mesh


def create_nanite_needles():
    """Cook the Nanite shader permutation without changing the original fir."""
    assets = ue.EditorAssetLibrary
    mel = ue.MaterialEditingLibrary
    usage = ue.MaterialUsage.MATUSAGE_NANITE
    name = "MI_NaniteNeedles"
    path = ROOT + "/" + name
    original = assets.load_asset(ROOT + "/MI_NeedleSprays")
    assert isinstance(original, ue.MaterialInstanceConstant)
    if assets.does_asset_exist(path):
        saved = assets.load_asset(path)
        assert saved.get_editor_property("parent") == original.get_editor_property("parent")
        assert mel.has_material_usage(saved, usage)
        return saved
    instance = ue.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, ROOT, original)
    assert instance and instance != original
    mel.set_material_usage_override(instance, usage, True, True)
    mel.update_material_instance(instance)
    assert mel.has_material_usage(instance, usage)
    assert assets.save_loaded_asset(instance, False)
    return instance

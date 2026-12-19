"""UE 5.9 private native static mesh authoring. Never called during play."""
import hashlib
import json
import os
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Vale
from ValeAudit import MATERIAL_SHA, RECEIPT, describe, require


def request(line, library=Vale, flag="-valeherbs", selector="-valeforms="):
    flags = line.lower().split()
    require({flag, "-unattended", "-renderoffscreen"} <= set(flags),
            "requires Core's private authoring window")
    subset = [arg.partition("=")[2] for arg in flags if arg.startswith(selector)]
    require(len(subset) <= 1, "duplicate form selection")
    if not subset:
        return list(library.HABITS)
    names = subset[0].split(",")
    selected = [name for name in library.HABITS if name.lower() in names]
    require(selected and len(selected) == len(names), "unknown or repeated name")
    return selected


def boundary():
    signal = os.environ.get("UNWRITTEN_REVIEW_YIELD")
    require(signal, "missing Core yield path")
    if Path(signal).exists():
        raise InterruptedError("release editor at Vale asset boundary")


def create(u, editor, material, name, expected, library=Vale, measure=describe, label="BIOSPHERE_VALE"):
    boundary()
    levels = [library.model(name, i) for i in range(4)]
    require(measure(name, levels) == expected, "unreviewed geometry "+name)
    models = []
    for m in levels:
        boundary()
        data = u.GeometryScriptSimpleMeshBuffers(
            vertices=[u.Vector(*v) for v in m.points],
            triangles=[u.IntVector(*v) for v in m.faces],
            normals=[u.Vector(*v) for v in m.normals],
            vertex_colors=[u.LinearColor(*v) for v in m.colors],
            uv0=[u.Vector2D(*v) for v in m.uv],
            uv1=[u.Vector2D(*v) for v in m.uv1])
        dynamic = u.DynamicMesh()
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(dynamic, data)
        models.append(dynamic)
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions(
        enable_collision=False, enable_nanite=False, enable_recompute_normals=False,
        enable_recompute_tangents=True)
    path = library.path(name)
    art, status = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh_lods(
        models, path, options)
    require(art and art.get_path_name() == path+"."+path.rsplit("/", 1)[1],
            f"native creation {path} {status}")
    art.set_material(0, material)
    for sign in ("positive", "negative"):
        art.set_editor_property(sign+"_bounds_extension", u.Vector(*expected["extensionCm"]))
    require(editor.get_lod_count(art) == 4 and art.get_material(0) == material, path)
    for i in range(4):
        build = editor.get_lod_build_settings(art, i)
        if build.get_editor_property("bGenerateLightmapUVs"):
            build.set_editor_property("bGenerateLightmapUVs", False)
            editor.set_lod_build_settings(art, i, build)
        if i:
            settings = editor.get_lod_reduction_settings(art, i)
            for key, value in (("BaseLODModel", i), ("percent_triangles", 1.),
                               ("percent_vertices", 1.), ("max_deviation", 0.)):
                settings.set_editor_property(key, value)
            editor.set_lod_reduction_settings(art, i, settings)
    require(editor.set_lod_screen_sizes(art, library.SIZES), path+" screens")
    require(editor.get_simple_collision_count(art) == 0 and
            editor.get_convex_collision_count(art) == 0, path+" collision")
    for i, count in enumerate(expected["triangles"]):
        actual = art.get_num_triangles(i)
        sections = art.get_num_sections(i)
        uv = editor.get_num_uv_channels(art, i)
        u.log(f"{label} form={name} lod={i} triangles={actual} expected={count} "
              f"vertices={art.get_num_vertices(i)} sections={sections} uv={uv}")
        require(actual == count and sections == 1 and uv >= 2, path+" native buffers")
    return art


def verify_material(source):
    require(source.stat().st_size == 51282 and
            hashlib.sha256(source.read_bytes()).hexdigest() == MATERIAL_SHA,
            "M_HerbWind changed, recheck mask and displacement before authoring")


def author(u, library=Vale, measure=describe, label="BIOSPHERE_VALE", selection=request, receipt=RECEIPT):
    names = selection(u.SystemLibrary.get_command_line())
    boundary()
    editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    require(editor and hasattr(u, "GeometryScript_NewAssetUtils"), "Geometry Script or editor missing")
    assets = u.EditorAssetLibrary
    content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    source = content/(library.MATERIAL[6:]+".uasset")
    verify_material(source)
    material = assets.load_asset(library.MATERIAL)
    require(isinstance(material, u.Material) and material.get_editor_property("two_sided") and
            material.get_path_name() == library.MATERIAL+".M_HerbWind", "missing two-sided herb material")
    require(material.get_editor_property("max_world_position_offset_displacement") == 36.,
            "unexpected herb WPO bound")
    edit = u.MaterialEditingLibrary
    pins = {str(k).lower() for k in edit.get_scalar_parameter_names(material)}
    vectors = {str(k).lower() for k in edit.get_vector_parameter_names(material)}
    require({"stemclass", "epoch", "response", "wetness", "grasslegcount", "grassprintcount"} <= pins
            and "wind" in vectors, "check wind and contact material")
    expected = json.loads(receipt.read_text(encoding="utf-8"))
    require(expected["revision"] == 1 and expected["material"] == library.MATERIAL and
            expected["materialSha256"] == MATERIAL_SHA and expected["screenSizes"] == library.SIZES,
            "catalog mismatch")
    rows = {r["name"]: r for r in expected["forms"]}
    for name in names:
        path = library.path(name)
        if assets.does_asset_exist(path) or (content/(path[6:]+".uasset")).exists():
            raise FileExistsError(path)
    # Validate all requested levels before persisting any asset. On a
    # partial save, inventory the outputs and request only missing forms.
    pending = [create(u, editor, material, name, rows[name], library, measure, label) for name in names]
    verify_material(source)
    for asset in pending:
        boundary()
        require(assets.save_loaded_asset(asset, False), "save "+asset.get_path_name())
        u.log(label+" saved "+asset.get_path_name())
    u.log(f"{label} PASS models={len(pending)}")


if __name__ == "__main__":
    import unreal
    author(unreal)

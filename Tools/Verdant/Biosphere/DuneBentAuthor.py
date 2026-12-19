"""Create a single new display mesh in Core's isolated authoring window."""
import hashlib
import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parents[1])]
import DuneBent as bent
from DuneBent import require
from ValeAuthor import boundary


def verify(content):
    for path, size, expected in ((bent.STOCK, 84711, bent.STOCK_SHA),
                                 (bent.MATERIAL, 53321, bent.MATERIAL_SHA)):
        asset = content/(path[6:]+".uasset")
        require(asset.stat().st_size == size and hashlib.sha256(asset.read_bytes()).hexdigest() == expected,
                "recheck seating and motion before using changed "+path)


def check_profile(i, source, rendered, base, ratio, proposed):
    # The original UE author supplied three source meshes but left automatic
    # reductions active. GetNumTriangles reads the *render* buffers.
    require(source == (1140, 342, 57)[i], f"stock source L{i}={source}")
    require(base == 0 and ratio == (1., .5, .25)[i], f"stock reduction L{i}={base}/{ratio}")
    require(rendered == 1140 if i == 0 else proposed <= rendered <= 1140,
            f"stock render L{i}={rendered}, proposed={proposed}")


def check_stock(u, editor, stock, receipt):
    require(isinstance(stock, u.StaticMesh) and stock.get_path_name() == bent.STOCK+".SM_Marram"
            and editor.get_lod_count(stock) == 3, "stock mesh or source tiers")
    options = u.GeometryScriptCopyMeshFromAssetOptions(request_tangents=False)
    for i, proposed in enumerate(receipt["triangles"]):
        lod = u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.SOURCE_MODEL, lod_index=i)
        mesh, status = u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(
            stock, u.DynamicMesh(), options, lod)
        require(status == u.GeometryScriptOutcomePins.SUCCESS, f"stock source read L{i}")
        source, rendered = mesh.get_triangle_count(), stock.get_num_triangles(i)
        settings = editor.get_lod_reduction_settings(stock, i)
        base = settings.get_editor_property("BaseLODModel")
        ratio = settings.get_editor_property("percent_triangles")
        u.log(f"BIOSPHERE_MARRAM lod={i} source={source} rendered={rendered} "
              f"base={base} ratio={ratio} proposed={proposed}")
        check_profile(i, source, rendered, base, ratio, proposed)


def selection(command_line):
    flags = command_line.lower().split()
    require({"-unattended", "-renderoffscreen"} <= set(flags) and
            sum(flags.count(f) for f in ("-dunebent", "-sunbent", "-tillerbent")) == 1, "one private grass author only")
    if "-tillerbent" in flags:
        import TillerBent
        return TillerBent, "BIOSPHERE_TILLER"
    if "-sunbent" in flags:
        import SunBent
        return SunBent, "BIOSPHERE_SUN"
    return bent, "BIOSPHERE_DUNE"


def author(u):
    from Fir import _dynamic
    from Marram import _patch
    recipe, label = selection(u.SystemLibrary.get_command_line())
    boundary()
    content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    verify(content)
    editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    assets = u.EditorAssetLibrary
    require(editor and hasattr(u, "GeometryScript_NewAssetUtils"), "Geometry Script or editor missing")
    path = recipe.PATH
    if assets.does_asset_exist(path) or (content/(path[6:]+".uasset")).exists():
        raise FileExistsError(path)
    stock, material = (assets.load_asset(name) for name in (bent.STOCK, bent.MATERIAL))
    receipt = json.loads(recipe.RECEIPT.read_text(encoding="utf-8"))
    check_stock(u, editor, stock, receipt)
    require(isinstance(material, u.Material) and material.get_path_name() == bent.MATERIAL+".M_StoneGrass"
            and material.get_editor_property("two_sided"), "motion material")
    edit = u.MaterialEditingLibrary
    scalars = {str(p).lower() for p in edit.get_scalar_parameter_names(material)}
    require({"grasslegcount", "grassprintcount"} <= scalars, "missing contacts")
    models = [recipe.model(_patch(i), i) for i in range(3)]
    require(recipe.describe(models) == receipt, "unreviewed mesh")
    boundary()
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions(
        enable_collision=False, enable_nanite=False, enable_recompute_normals=False,
        enable_recompute_tangents=True)
    art, status = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh_lods(
        [_dynamic(m) for m in models], path, options)
    require(art and art.get_path_name() == path+"."+path.rsplit("/", 1)[1], f"creation failed {status}")
    art.set_material(0, material)
    for sign in ("positive", "negative"):
        art.set_editor_property(sign+"_bounds_extension", u.Vector(*bent.PAD))
    require(editor.get_lod_count(art) == 3 and art.get_material(0) == material, "tiers or material")
    for i in range(3):
        build = editor.get_lod_build_settings(art, i)
        if build.get_editor_property("bGenerateLightmapUVs"):
            build.set_editor_property("bGenerateLightmapUVs", False)
            editor.set_lod_build_settings(art, i, build)
        if i:
            reduction = editor.get_lod_reduction_settings(art, i)
            for prop, value in (("BaseLODModel", i), ("percent_triangles", 1.),
                                ("percent_vertices", 1.), ("max_deviation", 0.)):
                reduction.set_editor_property(prop, value)
            editor.set_lod_reduction_settings(art, i, reduction)
    require(editor.set_lod_screen_sizes(art, bent.SIZES), "screens")
    for mesh in (stock, art):
        screens = list(editor.get_lod_screen_sizes(mesh))
        require(len(screens) == 3 and all(abs(a-b) < 1.e-5 for a, b in zip(screens, bent.SIZES)),
                "tier switch mismatch")
    require(editor.get_simple_collision_count(art) == 0 and editor.get_convex_collision_count(art) == 0,
            "collision")
    for i, count in enumerate(receipt["triangles"]):
        actual = art.get_num_triangles(i)
        sections = art.get_num_sections(i)
        uv = editor.get_num_uv_channels(art, i)
        u.log(f"{label} lod={i} triangles={actual} expected={count} "
              f"vertices={art.get_num_vertices(i)} sections={sections} uv={uv}")
        require(actual == count and sections == 1 and uv >= 1, "native buffers")
    for attr in ("origin", "box_extent"):
        a, b = (getattr(m.get_bounds(), attr) for m in (art, stock))
        require(max(abs(getattr(a, k)-getattr(b, k)) for k in "xyz") < .001, "native "+attr)
    verify(content)
    boundary()
    require(assets.save_loaded_asset(art, False), "save "+path)
    u.log(label+" PASS saved "+art.get_path_name())


if __name__ == "__main__":
    import unreal
    author(unreal)

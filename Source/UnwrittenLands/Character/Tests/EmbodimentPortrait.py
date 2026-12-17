"""One-time native authoring from EmbodimentPortraitBake.py. Never touch a map."""
from pathlib import Path
import json

ROOT = "/Game/UnwrittenLands/Characters/Portrait"
TEXTURE = "T_WandererPortrait"
MATERIAL = "M_WandererPortrait"
MESH = "SM_WandererHead"


def portrait_material(u, tools, texture):
    lib = u.MaterialEditingLibrary
    mat = tools.create_asset(MATERIAL, ROOT, u.Material, u.MaterialFactoryNew())
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
    mat.set_editor_property("opacity_mask_clip_value", .31)

    def node(kind, **props):
        expr = lib.create_material_expression(mat, getattr(u, "MaterialExpression" + kind))
        for key, value in props.items():
            expr.set_editor_property(key, value)
        return expr

    def connect(label, target, code, **pins):
        expr = node("Custom", description=label, code=code)
        for pin, (source, output) in pins.items():
            lib.add_custom_input(expr, pin)
            assert lib.connect_material_expressions(source, output, expr, pin), pin
        assert lib.connect_material_property(expr, "", target), label

    sample = node("TextureSample", texture=texture)
    colors = node("VertexColor")
    wet = node("ScalarParameter", parameter_name="FabricWetness", default_value=0.)
    drift = node("VectorParameter", parameter_name="HairDrift", default_value=u.LinearColor(0, 0, 0, 0))
    props = u.MaterialProperty
    surface = {"Regions": (colors, ""), "Damp": (wet, "")}
    connect("Skin, iris and chestnut strands", props.MP_BASE_COLOR, """
float rain = saturate(Damp);
float3 skin = Pigment.rgb * float3(.79, .82, .81) * (1.0 - .055*rain);
float3 lock = Pigment.rgb * float3(1.65, 1.05, .73) * (1.0 - .40*rain);
float3 brow = Pigment.rgb + float3(.022, .010, .007);
float3 base = lerp(skin, lock, Regions.r);
base = lerp(base, Pigment.rgb, Regions.g);
return saturate(lerp(base, brow, Regions.b));
""", Pigment=(sample, ""), **surface)
    connect("Cut strands and clear cornea", props.MP_OPACITY_MASK, """
// Preserve opaque skin across the margins of small UV charts at distant mips.
float coverage = saturate(dot(Regions.rgb, float3(1,1,1)));
return lerp(1.0, CoverageAlpha, coverage);
""", CoverageAlpha=(sample, "A"), Regions=(colors, ""))
    connect("Damp skin, slick hair and eye gloss", props.MP_ROUGHNESS, """
float rain = saturate(Damp);
float dry = lerp(.55, .47, Regions.r);
float sheen = lerp(.32, .245, Regions.r);
return lerp(lerp(dry, sheen, rain), .165, Regions.g);
""", **surface)
    connect("Weighted fringe and eyelids", props.MP_WORLD_POSITION_OFFSET, """
float t = frac((Seconds + Angles.z) / 13.7) * 13.7;
float d = min(min(abs(t-2.17), abs(t-5.48)), min(abs(t-5.81), abs(t-10.93)));
float blink = 1.0 - smoothstep(.024, .122, d);
float3 hair = Drift.xyz * (1.0 - .45*saturate(Damp));
// Rotate the two eyes independently about their fitted local pivots.
float3 p = LocalCm.xyz - float3(7.84,sign(LocalCm.y)*3.046,4.119);
float2 s = sin(Angles.xy), c = cos(Angles.xy);
float3 v = float3(c.y*p.x-s.y*p.z,p.y,s.y*p.x+c.y*p.z);
float3 delta = float3(c.x*v.x-s.x*v.y,s.x*v.x+c.x*v.y,v.z)-p;
float3 right = cross(Axis.xyz,Front.xyz);
float3 rotateEye = delta.x*Front.xyz + delta.y*right + delta.z*Axis.xyz;
return Weight * lerp(-Axis.xyz * (.93*blink), hair, Strand)+Eye*rotateEye;
""", Seconds=(node("Time"), ""), Axis=(node("ObjectOrientation"), ""),
            Strand=(colors, "R"), Weight=(colors, "A"), Drift=(drift, ""), Damp=(wet, ""),
            Eye=(colors, "G"), LocalCm=(node("PreSkinnedPosition"), ""),
            Angles=(node("VectorParameter", parameter_name="Gaze", default_value=u.LinearColor(0,0,0,0)), ""),
            Front=(node("VectorParameter", parameter_name="Facing", default_value=u.LinearColor(1,0,0,0)), ""))
    lib.layout_material_expressions(mat)
    assert not lib.recompile_material(mat)
    return mat


def author(u):
    assets = u.EditorAssetLibrary
    tools = u.AssetToolsHelpers.get_asset_tools()
    for name in (TEXTURE, MATERIAL, MESH):
        if assets.does_asset_exist(ROOT + "/" + name):
            raise RuntimeError("Preserving existing portrait asset " + name)
    source = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Local/Anatomy"
    data = json.loads((source / "PortraitMesh.json").read_text(encoding="ascii"))
    assert len(data["faces"]) == 19734
    # Explicit TextureFactory keeps only UE's project-relative source metadata.
    task = u.AssetImportTask()
    task.set_editor_property("filename", (source / (TEXTURE + ".png")).as_posix())
    task.set_editor_property("destination_path", ROOT)
    task.set_editor_property("factory", u.TextureFactory())
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("save", False)
    tools.import_asset_tasks([task])
    texture, = task.get_objects()
    assert isinstance(texture, u.Texture2D) and texture.get_name() == TEXTURE
    texture.set_editor_property("srgb", True)
    mat = portrait_material(u, tools, texture)
    buffers = u.GeometryScriptSimpleMeshBuffers(
        vertices=[u.Vector(*p) for p in data["vertices"]],
        triangles=[u.IntVector(*f) for f in data["faces"]],
        normals=[u.Vector(*n) for n in data["normals"]],
        vertex_colors=[u.LinearColor(*c) for c in data["colors"]],
        uv0=[u.Vector2D(*t) for t in data["uv"]])
    lods = []
    for count in (len(data["faces"]), 6500):
        dynamic = u.DynamicMesh()
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(dynamic, buffers)
        if lods:
            u.GeometryScript_MeshSimplification.apply_simplify_to_triangle_count(
                dynamic, count, u.GeometryScriptSimplifyMeshOptions())
        u.log(f"EMBODY_PORTRAIT LOD{len(lods)} tris={dynamic.get_triangle_count()}")
        lods.append(dynamic)
    opts = u.GeometryScriptCreateNewStaticMeshAssetOptions(
        enable_collision=False, enable_nanite=False, enable_recompute_tangents=True)
    mesh, status = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh_lods(
        lods, ROOT + "/" + MESH, opts)
    assert mesh, status
    mesh.set_material(0, mat)
    for direction in ("positive", "negative"):
        mesh.set_editor_property(direction + "_bounds_extension", u.Vector(4, 4, 4))
    sm = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    assert sm.get_lod_count(mesh) == 2 and sm.set_lod_screen_sizes(mesh, [1., .051])
    for asset in (texture, mat, mesh):
        assert assets.save_loaded_asset(asset, False), asset
    u.log("EMBODY_PORTRAIT PASS " + mesh.get_path_name())


if __name__ == "__main__":
    import traceback
    import unreal as ue
    options = ue.SystemLibrary.get_command_line().split()
    assert "-unattended" in options and "-AuthorWanderer" in options
    try:
        author(ue)
    except Exception:
        ue.log_error(traceback.format_exc())
        ue.log("EMBODY_PORTRAIT FAIL")
    finally:
        ue.SystemLibrary.quit_editor()

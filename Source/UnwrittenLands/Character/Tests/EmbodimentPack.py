"""Original canvas daypack. Run once in a dedicated editor with -AuthorTrailPack.
Local axes are forward X, right Y, up Z. Vertex alpha controls loose webbing.
No map saves or replacement of existing assets.
"""
from math import cos, sin, tau, sqrt, copysign, pi

ROOT = "/Game/UnwrittenLands/Characters"
CANVAS = (.134, .17, .102)
EDGE = (.089, .099, .053)
HIDE = (.125, .055, .021)
WAX = (.245, .139, .064)
BRASS = (.38, .23, .075)
WOOL = (.217, .26, .248)


def geometry(lod):
    points, colors, faces, normals, uv = [], [], [], [], []

    def vertex(position, n, shade, coords, flex=0.):
        length = sqrt(sum(v*v for v in n))
        normals.append(tuple(v/length for v in n))
        points.append(position)
        colors.append((*shade, flex))
        uv.append(coords)
        return len(points)-1

    def bridge(a, b):
        for i in range(len(a)-1):
            faces.extend([(a[i], b[i], a[i+1]), (a[i+1], b[i], b[i+1])])

    def bolster(center, radii, shade, exponent=.42, segments=16, roll=False):
        # Rounded gussets, closed end caps and a UV seam on the hidden front.
        count = max(8, segments >> lod)
        layers = 8 if lod == 0 else 4

        def signed(x, power):
            return copysign(abs(x)**power, x) if abs(x) > 1.e-8 else 0.

        def orient(x, y, z):
            return (x, z, -y) if roll else (x, y, z)

        prev = None
        for j in range(layers+1):
            lat = pi*(j/layers-.5)
            row = []
            for i in range(1 if j in (0, layers) else count+1):
                a = tau*i/count
                def sample(e):
                    return orient(signed(cos(lat), e)*signed(cos(a), e),
                                  signed(cos(lat), e)*signed(sin(a), e), signed(sin(lat), e))
                pos = [x+r*t for x, r, t in zip(center, radii, sample(exponent))]
                n = tuple(t/r for t, r in zip(sample(2-exponent), radii))
                if segments >= 20 and not roll:
                    pos[0] += .24*sin(1.1*pos[1]+.56*pos[2])*max(0., -sample(exponent)[0])
                tint = (.93+.07*cos(3*a+lat)) if j not in (0, layers) else 1.
                row.append(vertex(tuple(pos), n, tuple(v*tint for v in shade), (i/count, j/layers)))
            if j == 1:
                faces.extend((prev[0], b, c) for b, c in zip(row, row[1:]))
            elif j == layers:
                faces.extend((b, row[0], c) for b, c in zip(prev, prev[1:]))
            elif prev:
                bridge(prev, row)
            prev = row

    bolster((0, 0, 0), (9.2, 15., 19.), CANVAS, .5, 28)
    bolster((-.6, 0, -14.7), (9.3, 15.3, 5.), HIDE, .52, 20)
    bolster((-7.6, 0, -5.), (5.4, 12., 9.), EDGE, .44, 20)
    bolster((-10., 0, .9), (3.4, 12.3, 3.6), CANVAS, .48, 20)
    bolster((-1.6, 0, 10.6), (9.1, 15.65, 7.1), EDGE, .47, 24)
    bolster((-2.1, 0, 11.8), (9.45, 15.75, 6.2), CANVAS, .55, 24)
    bolster((0, 0, 20.), (6.3, 18., 6.3), WOOL, .78, 24, True)
    for side in (-1, 1):
        y = side*8.25
        bolster((0, y, 20.), (6.68, 1.15, 6.68), HIDE, .76, 20, True)
        bolster((-8.55, y, 14.), (1.25, 1.15, 6.65), HIDE, .48)
        bolster((-11.2, y, 7.2), (.8, 1.22, 5.7), WAX, .35)
        bolster((-12.1, y, 5.5), (.65, 1.82, 1.54), BRASS, .35)
        bolster((-12.71, y, 5.5), (.25, 1.09, .93), HIDE, .32)
        bolster((2.4, side*14.8, -6.), (5.9, 2.68, 8.65), CANVAS, .55)
        bolster((2.4, side*14.8, .48), (6.12, 2.8, 1.64), EDGE, .52)
        if lod == 0:
            for i in range(10):
                bolster((-13.4, side*(i+.5), -1.3), (.09, .30, .074), WAX, .8, 8)
            for i in range(3):
                bolster((-12.03, y, 8.+i*1.25), (.13, .18, .18), EDGE, .85, 8)
        prev = None
        for i in range(7):
            t = i/6
            row = [vertex((-12.9-1.3*sin(2.14*t)-t*1.1, y+d+side*t*.75, 4.5-10*t),
                          (-1., 0., .18), HIDE, (d, t), t*t) for d in (-.84, .84)]
            if prev:
                bridge(prev, row)
            prev = row
    return points, colors, faces, normals, uv


def author(u):
    assets = u.EditorAssetLibrary
    tools = u.AssetToolsHelpers.get_asset_tools()
    lib = u.MaterialEditingLibrary
    material_path, mesh_path = (ROOT+"/"+name for name in ("M_TrailCanvas", "SM_TrailPack"))
    if any(assets.does_asset_exist(p) for p in (material_path, mesh_path)):
        raise RuntimeError("Preserving existing pack assets")
    mat = tools.create_asset("M_TrailCanvas", ROOT, u.Material, u.MaterialFactoryNew())
    mat.set_editor_property("two_sided", True)

    def node(kind, **props):
        expr = lib.create_material_expression(mat, getattr(u, "MaterialExpression"+kind))
        for key, value in props.items():
            expr.set_editor_property(key, value)
        return expr

    def connect(label, target, code, **pins):
        expr = node("Custom", description=label, code=code)
        for pin, (source, output) in pins.items():
            lib.add_custom_input(expr, pin)
            assert lib.connect_material_expressions(source, output, expr, pin)
        assert lib.connect_material_property(expr, "", target)

    def scalar(key, default):
        return node("ScalarParameter", parameter_name=key, default_value=default), ""

    color = node("VertexColor")
    wet = scalar("FabricWetness", 0.)
    connect("Weathered weave", u.MaterialProperty.MP_BASE_COLOR, """
float2 fibres = TexCoord.xy * float2(106, 41);
float2 fade = saturate(1.0 - fwidth(fibres));
float2 weave = sin(fibres*6.283185)*fade;
float wear = .048*sin(53.0*TexCoord.y + 3*sin(17.0*TexCoord.x)) + .044*weave.x*weave.y;
return saturate(Tone.rgb * (1.0 + wear - .36*saturate(Moisture)));
""", Tone=(color, ""), TexCoord=(node("TextureCoordinate"), ""), Moisture=wet)
    connect("Rain sheen", u.MaterialProperty.MP_ROUGHNESS,
            "return saturate(DryFinish - .29*saturate(Moisture));",
            DryFinish=scalar("CanvasRoughness", .79), Moisture=wet)
    connect("Loose webbing", u.MaterialProperty.MP_WORLD_POSITION_OFFSET,
            "return BendCm.xyz * Loose;", Loose=(color, "A"),
            BendCm=(node("VectorParameter", parameter_name="StrapOffset",
                         default_value=u.LinearColor(0, 0, 0, 0)), ""))
    lib.layout_material_expressions(mat)
    assert not lib.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)
    lods = []
    for level in (0, 1):
        points, colors, faces, normals, uv = geometry(level)
        buffers = u.GeometryScriptSimpleMeshBuffers(
            vertices=[u.Vector(*p) for p in points],
            triangles=[u.IntVector(*f) for f in faces],
            normals=[u.Vector(*n) for n in normals],
            vertex_colors=[u.LinearColor(*c) for c in colors],
            uv0=[u.Vector2D(*t) for t in uv])
        dynamic = u.DynamicMesh()
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(dynamic, buffers)
        lods.append(dynamic)
        u.log(f"EMBODY_PACK level={level} tris={len(faces)}")
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions(
        enable_collision=False, enable_nanite=False, enable_recompute_tangents=True)
    mesh, status = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh_lods(
        lods, mesh_path, options)
    assert mesh, status
    mesh.set_material(0, mat)
    for direction in ("positive", "negative"):
        mesh.set_editor_property(direction+"_bounds_extension", u.Vector(5, 5, 1))
    sm = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    assert sm.get_lod_count(mesh) == 2 and sm.set_lod_screen_sizes(mesh, [1., .075])
    assert assets.save_loaded_asset(mesh, False)
    u.log("EMBODY_PACK PASS")


if __name__ == "__main__":
    import traceback
    import unreal as ue
    options = ue.SystemLibrary.get_command_line().split()
    assert "-unattended" in options and "-AuthorTrailPack" in options
    try:
        author(ue)
    except Exception:
        ue.log_error(traceback.format_exc())
        ue.log("EMBODY_PACK FAIL")
    finally:
        ue.SystemLibrary.quit_editor()

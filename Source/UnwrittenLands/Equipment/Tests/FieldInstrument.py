"""One-time authoring source for the editable Field Camera static mesh and finish."""
from math import cos, sin, copysign, pi, sqrt, tau
import traceback

ROOT = "/Game/UnwrittenLands/Equipment"
graphite = (.064, .073, .078, .36)
nickel = (.38, .36, .30, .28)
brass = (.63, .354, .123, .31)
hide = (.095, .04, .021, .76)
rubber = (.018, .021, .023, .68)
glass = (.016, .066, .082, .084)


def build(lod):
    vertices, colors, normals, tris, uvs = [], [], [], [], []

    # Superellipsoids. The long axis is Z for a dial, X for a lens.
    def solid(center, radius, finish, bevel=.2, lens=False, steps=16):
        n = max(8, steps >> lod)
        def power(v, exp):
            return copysign(abs(v)**exp, v) if abs(v) > 1e-8 else 0.
        for j in range(9):
            lat = pi*(j/8-.5)
            row = []
            for i in range(1 if j in (0, 8) else n+1):
                angle = tau*i/n
                def sample(e):
                    a = power(cos(lat), e)
                    x, y, z = a*power(cos(angle), e), a*power(sin(angle), e), power(sin(lat), bevel if e < 1 else 2-bevel)
                    return (z, y, -x) if lens else (x, y, z)
                exp = .999999 if lens else bevel
                pos = sample(exp)
                normal = [d/r for d,r in zip(sample(2-exp),radius)]
                length = sqrt(sum(t*t for t in normal))
                row.append(len(vertices))
                vertices.append(tuple(c+r*p for c,r,p in zip(center,radius,pos)))
                normals.append(tuple(t/length for t in normal))
                colors.append(finish)
                uvs.append((i/n,j/8))
            if j == 1:
                tris.extend((prev[0],b,c) for b,c in zip(row,row[1:]))
            elif j == 8:
                tris.extend((a,row[0],b) for a,b in zip(prev,prev[1:]))
            elif j:
                for a,b,c,d in zip(prev,row,prev[1:],row[1:]):
                    tris.extend(((a,b,c),(c,b,d)))
            prev = row

    solid((0,0,0),(2.17,7,4),graphite)
    solid((0,0,.02),(2.24,7.04,3.22),hide)
    solid((0,0,3.62),(2.29,7.08,.53),nickel)
    solid((0,0,-3.75),(2.29,7.08,.33),nickel)
    solid((1.74,5.72,-.25),(1.78,1.59,3.69),rubber,.45)
    solid((0,-.64,4.13),(2.48,2.14,1.24),graphite,.42)
    solid((-2.53,-.64,4.08),(.42,1.66,1.11),rubber)
    solid((-2.96,-.64,4.08),(.09,1.06,.69),glass)
    solid((-2.22,0,.08),(.21,5.14,2.88),rubber)
    solid((-2.45,-.59,.1),(.07,4.18,2.34),glass)
    for side in (-1,1):
        solid((0,side*7.15,2.44),(.56,.47,.45),brass,.6)
        solid((.06,side*5.14,4.4),(1.21,1.21,.45),graphite,.64)
        solid((.06,side*5.14,4.87),(.92,.92,.09),nickel,.68)
        solid((.5,side*5.14,4.97),(.39,.07,.024),rubber)
    solid((2.31,5.67,3.67),(.65,.65,.38),brass,.58)
    for x,width,r,finish in [(2.35,.39,3.55,nickel),(3,.33,3.46,graphite),(3.47,.18,3.45,brass),
                             (4.23,.62,3.26,graphite),(5.61,.81,3.4,rubber),(6.57,.17,3.41,nickel),
                             (7.18,.5,3.36,graphite),(7.7,.13,3.26,rubber),(7.82,.18,2.87,glass),
                             (7.96,.07,2.09,(.008,.013,.021,.115)),(8.03,.074,1.21,glass)]:
        solid((x,-.69,0),(width,r,r),finish,.18,True,48)
    if not lod:
        for i in range(48):
            a = i*tau/48
            solid((5.62,-.69+3.4*cos(a),3.4*sin(a)),(.59,.073,.073),graphite,.65,False,8)
        for i in range(-5,6):
            a = pi/2+i*.18
            solid((4.21,-.69+3.26*cos(a),3.26*sin(a)),(.32 if i%2 else .2,.052,.052),
                  brass if i==0 else nickel,.5,False,8)
    return vertices, colors, normals, tris, uvs


def author(u):
    assets = u.EditorAssetLibrary
    path = ROOT+"/SM_FieldCamera"
    assert not any(assets.does_asset_exist(p) for p in (path,ROOT+"/M_FieldFinish"))
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset("M_FieldFinish", ROOT, u.Material, u.MaterialFactoryNew())
    edit = u.MaterialEditingLibrary
    shade = edit.create_material_expression(mat,u.MaterialExpressionVertexColor)
    assert edit.connect_material_property(shade,"",u.MaterialProperty.MP_BASE_COLOR)
    assert edit.connect_material_property(shade,"A",u.MaterialProperty.MP_ROUGHNESS)
    metal = edit.create_material_expression(mat,u.MaterialExpressionCustom)
    metal.set_editor_property("code","return smoothstep(.16,.25,Finish)*(1-smoothstep(.4,.58,Finish));")
    edit.add_custom_input(metal,"Finish")
    assert edit.connect_material_expressions(shade,"A",metal,"Finish")
    assert edit.connect_material_property(metal,"",u.MaterialProperty.MP_METALLIC)
    edit.layout_material_expressions(mat)
    edit.recompile_material(mat)
    assert assets.save_loaded_asset(mat,False)
    meshes = []
    for lod in range(2):
        v,c,n,f,t = build(lod)
        buf = u.GeometryScriptSimpleMeshBuffers(vertices=[u.Vector(*x) for x in v],
                normals=[u.Vector(*x) for x in n],triangles=[u.IntVector(*x) for x in f],
                vertex_colors=[u.LinearColor(*x) for x in c],uv0=[u.Vector2D(*x) for x in t])
        meshes.append(u.DynamicMesh())
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(meshes[-1],buf)
        u.log(f"FIELD_ASSET lod={lod} triangles={len(f)}")
    opts = u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_collision=False,enable_nanite=False,enable_recompute_tangents=True)
    mesh, result = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh_lods(meshes,path,opts)
    assert mesh, result
    mesh.set_material(0,mat)
    assert u.get_editor_subsystem(u.StaticMeshEditorSubsystem).set_lod_screen_sizes(mesh,[1.,.08])
    assert assets.save_loaded_asset(mesh,False)
    u.log("FIELD_ASSET PASS")


if __name__ == "__main__":
    import unreal
    assert {"-unattended","-AuthorFieldCamera"} <= set(unreal.SystemLibrary.get_command_line().split())
    try:
        author(unreal)
    except Exception:
        unreal.log_error(traceback.format_exc())
    finally:
        unreal.SystemLibrary.quit_editor()

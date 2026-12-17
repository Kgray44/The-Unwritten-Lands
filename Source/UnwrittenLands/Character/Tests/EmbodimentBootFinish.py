"""Create M_TrackLeather once with -unattended -AuthorTrackLeather.

The editor reads both local SK_HillBoots LODs to confirm the side convention.
Only the new material is saved. The existing mesh keeps its default material.
"""
from pathlib import Path
import sys
import traceback


def check_sides(bindings):
    # The two surfaces are disconnected. No boot may straddle X=0, even
    # when the animated feet cross in world space.
    left = right = 0
    clearance = float("inf")
    for x, bone in bindings:
        if abs(x) <= 1. or not bone.endswith("_l" if x > 0. else "_r"):
            raise ValueError(f"Unexpected boot binding at x={x:.3f} cm to {bone}")
        left += int(x > 0.)
        right += int(x < 0.)
        clearance = min(clearance, abs(x))
    if not left or not right:
        raise ValueError("Both boot surfaces are required")
    return left, right, clearance


def bindings(u, boots, level):
    mesh, status = u.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        boots, u.DynamicMesh(), u.GeometryScriptCopyMeshFromAssetOptions(),
        u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.SOURCE_MODEL, lod_index=level))
    query = u.GeometryScript_MeshQueries
    weights = u.GeometryScript_BoneWeights
    assert weights.mesh_has_bone_weights(mesh)[-1], status
    names = {b.index: str(b.name) for b in weights.get_all_bones_info(mesh)[-1]}
    for i in range(query.get_vertex_count(mesh)):
        p, valid = query.get_vertex_position(mesh, i)
        assert valid
        _, influences, valid = weights.get_vertex_bone_weights(mesh, i)
        assert valid and influences
        yield p.x, names[max(influences, key=lambda b: b.weight).bone_index]


def author(u, welt=False):
    from EmbodimentTailor import ROOT, material
    assets = u.EditorAssetLibrary
    target = ROOT+("/M_WeltLeather" if welt else "/M_TrackLeather")
    if assets.does_asset_exist(target):
        raise RuntimeError("Preserving existing "+target)
    boots = assets.load_asset(ROOT+"/SK_HillBoots")
    assert boots, "Requires the local Hill boot binding"
    for level in (0, 1):
        left, right, clearance = check_sides(bindings(u, boots, level))
        u.log(f"EMBODY_BOOTS lod={level} left_pos_x={left} right_neg_x={right} clearance_cm={clearance:.2f}")
    finish = material(u, track_leather=True, welt=welt)
    assert finish and assets.does_asset_exist(target)


if __name__ == "__main__":
    import unreal as ue
    args = ue.SystemLibrary.get_command_line().split()
    assert "-unattended" in args
    location = str(Path(__file__).resolve().parent)
    sys.path.insert(0, location)
    try:
        assert len(set(args)&{"-AuthorTrackLeather","-AuthorWeltLeather"})==1
        welt = "-AuthorWeltLeather" in args
        author(ue,welt)
        ue.log("EMBODY_AUTHOR PASS "+("M_WeltLeather" if welt else "M_TrackLeather"))
    except Exception:
        ue.log_error(traceback.format_exc())
        ue.log("EMBODY_AUTHOR FAIL boots")
    finally:
        sys.path.remove(location)
        ue.SystemLibrary.quit_editor()

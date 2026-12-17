"""Read back built temple normals from both editor render LODs.

Use -unattended -CheckTempleNormals after authoring Ash and Elm. The
static meshes stay untouched. Nothing here enables CPU access for cooking.
"""
import math
import statistics
import traceback


def temple_samples(u, asset, level):
    lod = u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.RENDER_DATA, lod_index=level)
    mesh, status = u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(
        asset, u.DynamicMesh(), u.GeometryScriptCopyMeshFromAssetOptions(), lod)
    q = u.GeometryScript_MeshQueries
    count = mesh.get_triangle_count()
    assert count > 5000 and q.get_has_triangle_normals(mesh), status
    samples = {}
    for tri in range(count):
        valid, *pos = q.get_triangle_positions(mesh,tri)
        assert valid
        if not any(in_band(v) for v in pos):
            continue
        _,a,b,c,valid = q.get_triangle_normals(mesh,tri)
        assert valid
        for p,n in zip(pos,(a,b,c)):
            if in_band(p):
                key = tuple(round(v,4) for v in (p.x,p.y,p.z))
                samples.setdefault(key,set()).add((n.x,n.y,n.z))
    return count,samples


def in_band(v):
    return abs(v.y)>7.55 and v.x>-1. and 4.<v.z<12.5


def unit(x,y,z,normal=True):
    length = math.sqrt(x*x+y*y+z*z)
    assert .9 < length < 1.1 if normal else length > 1.e-5
    return x/length,y/length,z/length


def angle(x,y):
    dot = sum(a*b for a,b in zip(x,y))
    return math.degrees(math.acos(max(-1.,min(1.,dot))))


def compare(before,after):
    # Position keys avoid relying on LOD simplification or vertex ordering.
    # Discard splits at the same location rather than averaging a seam.
    changed = 0
    previous, current = [],[]
    for k in sorted(before.keys() & after.keys()):
        if len(before[k])!=1 or len(after[k])!=1:
            continue
        a = unit(*next(iter(before[k])))
        b = unit(*next(iter(after[k])))
        x,y,z = k
        scalp = unit(x/144.,y/100.,(z-5.)/121.,normal=False)
        changed += int(angle(a,b)>2.)
        previous.append(angle(a,scalp))
        current.append(angle(b,scalp))
    assert len(previous)>35 and changed>20, (len(before),len(after),len(previous),changed)
    old,new = statistics.median(previous),statistics.median(current)
    assert new < old, (old,new)
    return len(previous),changed,old,new


def run(u):
    root = "/Game/UnwrittenLands/Characters/Portrait/"
    heads = [u.EditorAssetLibrary.load_asset(root+"SM_"+name+"Face") for name in ("Ash","Elm")]
    sm = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    assert all(h and sm.get_lod_count(h)==2 for h in heads)
    for level in (0,1):
        (n,a),(m,b) = [temple_samples(u,h,level) for h in heads]
        assert (level==0)==(min(n,m)>20000), (n,m)
        matched,changed,old,new = compare(a,b)
        u.log(f"EMBODY_NORMALS lod={level} tris={n}/{m} locations={matched} changed={changed} "
              f"median_from_scalp_deg={old:.2f}/{new:.2f}")


if __name__=="__main__":
    import unreal as ue
    flags = ue.SystemLibrary.get_command_line().split()
    assert "-unattended" in flags and "-CheckTempleNormals" in flags
    try:
        run(ue)
        ue.log("EMBODY_NORMALS PASS")
    except Exception:
        ue.log_error(traceback.format_exc())
        ue.log("EMBODY_NORMALS FAIL")
    finally:
        ue.SystemLibrary.quit_editor()

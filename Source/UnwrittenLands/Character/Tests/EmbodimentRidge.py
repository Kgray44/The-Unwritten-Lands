"""Check the local Hill tunic's armhole binding. Never modify a source asset.

Run -unattended -ProbeRidge from a dedicated UE 5.9 editor. The fitted
skeleton and bone influences remain local. Report aggregate diagnostics.
"""
from collections import defaultdict
from itertools import product
from math import dist, floor, tau
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from EmbodimentTailor import Cloth, ROOT, WOOL, body, steps


def panel(lod):
    cloth = Cloth(lod)
    cloth.cut(lambda z,a: body(z,a+.19), steps(90.,149.,48 if not lod else 24),
              WOOL,64,0.,tau)
    return cloth.p, 64 >> lod


def identify(positions, lod):
    # Both source LODs have distinct cuts. Match the original bodice
    # patch by position only, ignoring buffer order and the duplicated seam.
    pos, span = panel(lod)
    keys = defaultdict(list)
    for i,p in enumerate(pos):
        row,col = divmod(i,span+1)
        if col < span:
            bins = [range(floor((x-.004)*5),floor((x+.004)*5)+1) for x in p]
            for key in product(*bins):
                keys[key].append(((row,col),p))
    result = defaultdict(list)
    for i,p in positions:
        if p[2]<89. or p[2]>150. or abs(p[0])>23.:
            continue
        key = tuple(floor(x*5) for x in p)
        choices = keys.get(key,())
        matches = [rc for rc,x in choices if dist(p,x)<.004]
        if len(matches)>1:
            raise ValueError("Ambiguous matching vertices")
        if matches:
            result[matches[0]].append(i)
    return result


def influence(api,mesh,index):
    _,items,valid = api.get_vertex_bone_weights(mesh,index)
    assert valid and items
    weights = {item.bone_index:item.weight for item in items}
    assert min(weights.values())>=0. and abs(sum(weights.values())-1.)<.012
    return weights


def inspect(u,mesh,lod,label):
    query = u.GeometryScript_MeshQueries
    api = u.GeometryScript_BoneWeights
    names = {b.index:str(b.name) for b in api.get_all_bones_info(mesh)[-1]}
    assert names and "spine_04" in names.values()
    def vertices():
        for i in range(query.get_vertex_count(mesh)):
            v,valid = query.get_vertex_position(mesh,i)
            if valid:
                yield i,(v.x,v.y,v.z)
    points,span = panel(lod)
    loc = identify(vertices(),lod)
    expected = len(points)//(span+1)*span
    u.log(f"EMBODY_BIND {label} lod={lod} matches={len(loc)}/{expected} "
          f"seam_copies={sum(map(len,loc.values()))-len(loc)}")
    rows = defaultdict(list)
    weights = {}
    for (r,c),indices in loc.items():
        x,y,z = points[r*(span+1)+c]
        if z<110. or abs(x)<9.:
            continue
        w = weights[r,c] = influence(api,mesh,indices[0])
        arm = sum(v for k,v in w.items() if "arm" in names[k] or "hand" in names[k])
        shoulder = sum(v for k,v in w.items() if "clavicle" in names[k])
        rows[int(z//4)*4].append((arm,shoulder,r,c))
    for z,items in sorted(rows.items()):
        arm,_,r,c = max(items)
        hot = [row for row in items if row[0]>.03]
        clav = max(x[1] for x in items)
        peak = ",".join(f"{names[k]}={v:.3f}" for k,v in weights[r,c].items())
        u.log(f"EMBODY_ROWS {label} lod={lod} z={z} arm={arm:.3f} clavicle={clav:.3f} "
              f"strong={len(hot)}/{len(items)} peak={peak}")
    assert len(loc)>.93*expected and rows
    return loc,names


def run(u):
    asset = u.EditorAssetLibrary.load_asset(ROOT+"/SK_HillTunic")
    assert asset
    copy = u.GeometryScript_AssetUtils
    for lod in (0,1):
        mesh,_ = copy.copy_mesh_from_skeletal_mesh(
            asset,u.DynamicMesh(),u.GeometryScriptCopyMeshFromAssetOptions(),
            u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.SOURCE_MODEL,lod_index=lod))
        inspect(u,mesh,lod,"Hill")
    u.log("EMBODY_AUTHOR PASS local Hill binding measurements")


if __name__=="__main__":
    import traceback
    import unreal as ue
    args = ue.SystemLibrary.get_command_line().split()
    assert "-unattended" in args
    try:
        assert "-ProbeRidge" in args
        run(ue)
    except Exception:
        ue.log_error(traceback.format_exc())
        ue.log("EMBODY_AUTHOR FAIL")
    finally:
        ue.SystemLibrary.quit_editor()

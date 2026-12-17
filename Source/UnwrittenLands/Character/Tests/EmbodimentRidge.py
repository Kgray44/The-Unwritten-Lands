"""Check the local Hill tunic's armhole binding. Never modify a source asset.

Run -unattended -ProbeRidge from a dedicated UE 5.9 editor. The fitted
skeleton and bone influences remain local. Use -AuthorRidge instead to
create a separate local binding, then -VerifyRidge in a fresh process.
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
        if p[2]<88. or p[2]>150. or abs(p[0])>23.:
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


def smooth(a,b,x):
    t = max(0.,min(1.,(x-a)/(b-a)))
    return t*t*(3.-2.*t)


def refit(point,weights,names,limit):
    x,_,z = point
    # Keep the waist and collar intact. Zero arm pull over the ribs,
    # then ease it back in across the shoulder cap. The sleeve is separate.
    fade = smooth(7.,12.,abs(x))*smooth(115.,120.,z)*(1.-smooth(132.,145.,z))
    arms = [k for k in weights if "arm" in names[k] or "hand" in names[k]]
    if not arms or not fade:
        return weights
    out = weights.copy()
    recovered = 0.
    for k in arms:
        recovered += out[k]*fade
        out[k] *= 1.-fade

    # Some original vertices have *only* arm influences. Approximate
    # the neighboring rib cage blend even there, without adding clavicle lift.
    upper = .45+.55*smooth(120.,133.,z)
    for label,part in (("spine_03",1.-upper),("spine_04",upper)):
        key = next(k for k,v in names.items() if v==label)
        out[key] = out.get(key,0.)+part*recovered
    keys = sorted(out,key=out.get,reverse=True)[:limit]
    kept = {k:out[k] for k in keys if out[k]>=1./65535}
    total = sum(kept.values())
    return {k:v/total for k,v in kept.items()}


def apply(u,mesh,lod,loc,names):
    api = u.GeometryScript_BoneWeights
    points,span = panel(lod)
    assert len(loc)==len(points)//(span+1)*span, "Unknown torso cut, preserve original"
    rows = [(i,points[r*(span+1)+c],influence(api,mesh,i))
            for (r,c),indices in loc.items() for i in indices]
    limit = max(len(w) for _,_,w in rows)
    changed = 0
    for i,p,w in rows:
        revised = refit(p,w,names,limit)
        if w==revised:
            continue
        edits = [u.GeometryScriptBoneWeight(bone_index=k,weight=v) for k,v in revised.items()]
        _,valid = api.set_vertex_bone_weights(mesh,i,edits)
        assert valid
        actual = influence(api,mesh,i)
        assert len(actual)<=limit
        assert max(abs(actual.get(k,0.)-v) for k,v in revised.items())<.001
        changed += 1
    assert 0<changed<len(rows)//2
    u.log(f"EMBODY_REFIT lod={lod} changed={changed}/{len(rows)} panel_limit={limit}")


def read(u,asset,lod):
    mesh,_ = u.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        asset,u.DynamicMesh(),u.GeometryScriptCopyMeshFromAssetOptions(),
        u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.SOURCE_MODEL,lod_index=lod))
    assert u.GeometryScript_BoneWeights.mesh_has_bone_weights(mesh)[-1]
    return mesh


def compare(u,original,fitted,lod,loc,names):
    # A rebuilt skeletal mesh may reorder vertices. Match position and
    # influence data together so coincident sleeve and seam copies count.
    query = u.GeometryScript_MeshQueries
    api = u.GeometryScript_BoneWeights
    ids = {i for indices in loc.values() for i in indices}
    after = defaultdict(list)
    before_names = {b.index:str(b.name) for b in api.get_all_bones_info(original)[-1]}
    def records(mesh,labels):
        for i in range(query.get_vertex_count(mesh)):
            pos,ok = query.get_vertex_position(mesh,i)
            assert ok
            p = (pos.x,pos.y,pos.z)
            w = influence(api,mesh,i)
            yield i,p,{labels[k]:v for k,v in w.items() if v>0.}
    for i,p,w in records(fitted,names):
        after[p].append((i,w))
    count = changed = outside = max_old = max_new = 0
    for i,p,w in records(original,before_names):
        candidates = after[p]
        assert candidates, ("missing position",lod,i)
        def difference(item):
            other = item[1]
            return max(abs(w.get(k,0.)-other.get(k,0.)) for k in w.keys()|other.keys())
        chosen = min(candidates,key=difference)
        candidates.remove(chosen)
        count += 1
        max_old = max(max_old,len(w))
        max_new = max(max_new,len(chosen[1]))
        delta = difference(chosen)
        if chosen[0] not in ids or p[2]<=115. or p[2]>=145. or abs(p[0])<=7.:
            outside += 1
            assert delta<.001, ("non-target weights changed",lod,i,delta)
        if delta>=.001:
            changed += 1
    assert not any(after.values()) and 0<changed<=count-outside
    assert max_new<=max_old
    u.log(f"EMBODY_REFIT verified lod={lod} verts={count} triangles={fitted.get_triangle_count()} "
          f"outside={outside} changed={changed} max_influences={max_old}/{max_new}")


def run(u,author,verify):
    assets = u.EditorAssetLibrary
    asset = assets.load_asset(ROOT+"/SK_HillTunic")
    assert asset
    target = ROOT+"/SK_RidgeTunic"
    if author:
        assert not assets.does_asset_exist(target), "Ridge already exists, preserve edits"
    lods = []
    for lod in (0,1):
        mesh = read(u,asset,lod)
        loc,names = inspect(u,mesh,lod,"Hill")
        if author:
            apply(u,mesh,lod,loc,names)
        lods.append(mesh)
    skeleton = asset.get_editor_property("skeleton")
    if author:
        options = u.GeometryScriptCreateNewSkeletalMeshAssetOptions(
            enable_recompute_tangents=True,
            materials={"Cloth":assets.load_asset(ROOT+"/SM_HillTunic").get_material(0)},
            use_mesh_bone_proportions=True)
        assert not assets.does_asset_exist(target)
        fitted,outcome = u.GeometryScript_NewAssetUtils.create_new_skeletal_mesh_asset_from_mesh_lods(
            lods,skeleton,target,options)
        assert fitted, outcome
        assert fitted.get_editor_property("skeleton")==skeleton
        assert assets.save_loaded_asset(fitted,False)
    if author or verify:
        fitted = assets.load_asset(target)
        assert fitted and fitted.get_editor_property("skeleton")==skeleton
        subsystem = u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
        for lod,original in enumerate(lods):
            sections = [subsystem.get_num_sections(item,lod) for item in (asset,fitted)]
            u.log(f"EMBODY_REFIT lod={lod} sections={sections}")
            assert sections==[1,1]
            mesh = read(u,fitted,lod)
            assert mesh.get_triangle_count()==original.get_triangle_count()
            loc,names = inspect(u,mesh,lod,"Ridge")
            if verify:
                compare(u,original,mesh,lod,loc,names)
            points,span = panel(lod)
            assert len(loc)==len(points)//(span+1)*span
            for (r,c),ids in loc.items():
                x,y,z = points[r*(span+1)+c]
                if abs(x)>=12. and 120.<=z<=132.:
                    for i in ids:
                        w = influence(u.GeometryScript_BoneWeights,mesh,i)
                        assert not any("arm" in names[k] and v>.001 for k,v in w.items())
    u.log(f"EMBODY_AUTHOR PASS binding measurements authored={author} verified={author or verify}")


if __name__=="__main__":
    import traceback
    import unreal as ue
    args = ue.SystemLibrary.get_command_line().split()
    assert "-unattended" in args
    try:
        assert sum(args.count(k) for k in ("-ProbeRidge","-AuthorRidge","-VerifyRidge"))==1
        run(ue,"-AuthorRidge" in args,"-VerifyRidge" in args)
    except Exception:
        ue.log_error(traceback.format_exc())
        ue.log("EMBODY_AUTHOR FAIL")
    finally:
        ue.SystemLibrary.quit_editor()
